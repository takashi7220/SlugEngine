"""ビルド・テスト・チェックの入口（ci.bat から呼ぶ）。成否は終了コードで返す。

  ci.bat                      pr と同じ
  ci.bat pr                   チェック、差分ビルド、GPU 不要のテスト
  ci.bat nightly              チェック、フルビルド（Debug・Release）、全テスト、ビルド時間の記録
  ci.bat check                フォーマット、規約、文書、スクリプト自身のテスト
  ci.bat format               変更した行を整形する
  ci.bat build [ターゲット ...]  ビルドだけ（例：ci.bat build core）
  ci.bat test [ターゲット ...]   ビルドしてテスト（例：ci.bat test core_unit --filter Tick*）

ビルドの仕組みを CMake から Sharpmake に移すときは、configure と build_targets だけを差し替える。
"""
import argparse
import csv
import ctypes
import datetime
import json
import os
import re
import shutil
import subprocess
import sys
import time
import xml.etree.ElementTree as ElementTree

from common import CI_DIR, ENGINE_DIR, REPO_DIR, WORKSPACE_DIR, relative, setup_output

OUTPUT_DIR = WORKSPACE_DIR / "ci"
BUILD_DIR = OUTPUT_DIR / "build"
TEST_BIN_DIR = WORKSPACE_DIR / "tests"
MAX_ERRORS = 20
TEST_TIMEOUT_SECONDS = 600
KNOWN = json.loads((CI_DIR / "known_issues.json").read_text(encoding="utf-8"))

DIAGNOSTIC = re.compile(
    r"^\s*(?:\d+>)?(?P<file>(?:[A-Za-z]:)?[^\s:][^:]*?)\s*(?:\((?P<line>\d+)(?:,(?P<column>\d+))?\))?\s*:\s*"
    r"(?:fatal )?error\s*(?P<code>\w+)?\s*:\s*(?P<message>.*?)(?:\s+\[[^\]]+proj\S*\])?\s*$")


def summarize_errors(log):
    """ビルドのログから、重複を除いたエラーを取り出す。"""
    errors = []
    for line in log.splitlines():
        m = DIAGNOSTIC.match(line)
        if not m:
            continue
        place = m.group("file")
        if os.path.isabs(place):
            place = relative(place) or place
        if m.group("line"):
            place += ":" + m.group("line")
        code = " " + m.group("code") if m.group("code") else ""
        text = "%s: error%s: %s" % (place, code, m.group("message"))
        if text not in errors:
            errors.append(text)
    return errors


def run_logged(command, log_name):
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    log_path = OUTPUT_DIR / log_name
    # MSBuild とコンパイラの出力を英語にそろえ、エラーを読み取れるようにする
    # MSBuild のプロセスを使い回さない。同じPCで動くAI用と CI 用のランナーが共有すると、片方のジョブの終了で止められる
    env = dict(os.environ, VSLANG="1033", DOTNET_CLI_UI_LANGUAGE="en", MSBUILDDISABLENODEREUSE="1")
    result = subprocess.run(command, cwd=ENGINE_DIR, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        log = result.stdout.decode("utf-8")
    except UnicodeDecodeError:
        log = result.stdout.decode("cp932", "replace")
    log_path.write_text(log, encoding="utf-8")
    return result.returncode, log, log_path


def report_failure(title, log, log_path):
    errors = summarize_errors(log)
    print("[失敗] %s（エラー %d件）" % (title, len(errors)))
    for error in errors[:MAX_ERRORS]:
        print("  " + error)
    if len(errors) > MAX_ERRORS:
        print("  ほか %d件" % (len(errors) - MAX_ERRORS))
    if not errors:
        for line in [l for l in log.splitlines() if l.strip()][-MAX_ERRORS:]:
            print("  " + line)
    print("  ログ全体：%s" % relative(log_path))


def configure():
    """追加・削除したソースを拾うため、毎回実行する。"""
    command = ["cmake", "-S", str(ENGINE_DIR), "-B", str(BUILD_DIR), "-G", "Visual Studio 18 2026",
               "-A", "x64", "-T", "ClangCL", "-DSLUG_BUILD_THIRDPARTY=OFF"]
    code, log, log_path = run_logged(command, "configure.log")
    if code != 0:
        report_failure("プロジェクトの生成", log, log_path)
    return code == 0


def available_targets():
    """生成したソリューションから、ライブラリとテストの {ターゲット: プロジェクトのパス} を作る。"""
    solution = (BUILD_DIR / "SlugEngine.slnx").read_text(encoding="utf-8")
    paths = re.findall(r'Path="((?:libs|tests)[\\/][^"]*\.vcxproj)"', solution)
    return {os.path.splitext(os.path.basename(path))[0]: path for path in paths}


def find_msbuild():
    cache = (BUILD_DIR / "CMakeCache.txt").read_text(encoding="utf-8")
    instance = re.search(r"^CMAKE_GENERATOR_INSTANCE:INTERNAL=([^,\n]+)", cache, re.MULTILINE).group(1)
    return os.path.join(instance, "MSBuild", "Current", "Bin", "amd64", "MSBuild.exe")


def build_targets(targets, config):
    # cmake --build はターゲットごとに MSBuild を起動して遅いため、1回の MSBuild でまとめてビルドする
    paths = available_targets()
    project = BUILD_DIR / "ci_targets.proj"
    project.write_text(
        '<Project DefaultTargets="Build">\n  <ItemGroup>\n'
        + "".join('    <Target_ Include="%s" />\n' % paths[t] for t in targets)
        + '  </ItemGroup>\n  <Target Name="Build">\n'
        '    <MSBuild Projects="@(Target_)" BuildInParallel="true" ContinueOnError="ErrorAndContinue" />\n'
        "  </Target>\n</Project>\n", encoding="utf-8")
    command = [find_msbuild(), str(project), "/m", "/nologo", "/v:minimal",
               "/p:Configuration=" + config, "/p:Platform=x64"]
    start = time.monotonic()
    code, log, log_path = run_logged(command, "build_%s.log" % config)
    seconds = time.monotonic() - start
    if code != 0:
        report_failure("ビルド（%s）" % config, log, log_path)
    else:
        print("[成功] ビルド（%s、%d秒）" % (config, seconds))
    return code == 0, seconds


def select_targets(names):
    available = available_targets()
    unknown = sorted(set(names) - set(available))
    if unknown:
        print("[失敗] ターゲットがない：%s" % "、".join(unknown))
        print("  使えるもの：%s" % "、".join(sorted(available)))
        return None
    if names:
        return names
    for name, reason in KNOWN["build_exclude"].items():
        print("[除外] ビルド %s：%s" % (name, reason))
    return [t for t in available if t not in KNOWN["build_exclude"]]


def is_test(name):
    return name.endswith(("_unit", "_integration", "_smoke_test"))


def make_test_environment(run_dir, report, test_filter):
    # 一時フォルダを分け、同じPCで同時に動くAI用と CI 用のランナーのテストが、ファイルを取り合わないようにする
    temp = str(run_dir / ".tmp")
    # Main.cpp が引数を GoogleTest に渡さないテストがあるため、環境変数で指定する
    env = dict(os.environ, GTEST_OUTPUT="xml:" + str(report), TEMP=temp, TMP=temp)
    if test_filter:
        env["GTEST_FILTER"] = test_filter
    return env


def run_test(name, config, test_filter):
    run_dir = OUTPUT_DIR / "run" / name
    (run_dir / ".tmp").mkdir(parents=True, exist_ok=True)
    report = run_dir / "report.xml"
    report.unlink(missing_ok=True)
    env = make_test_environment(run_dir, report, test_filter)
    log_path = run_dir / "output.log"
    label = "テスト %s（%s）" % (name, config)
    with open(log_path, "wb") as log:
        try:
            code = subprocess.run([str(TEST_BIN_DIR / config / (name + ".exe"))], cwd=run_dir, env=env,
                                  stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                                  timeout=TEST_TIMEOUT_SECONDS).returncode
        except subprocess.TimeoutExpired:
            print("[失敗] %s：%d秒で終わらない。ログ：%s" % (label, TEST_TIMEOUT_SECONDS, relative(log_path)))
            return False

    root = ElementTree.parse(report).getroot() if report.exists() else None
    total = int(root.get("tests")) if root is not None else 0
    disabled = int(root.get("disabled")) if root is not None else 0
    failures = []
    for case in root.iter("testcase") if root is not None else ():
        for failure in case.findall("failure"):
            message = " ".join((failure.get("message") or "").split())
            failures.append("%s.%s: %s" % (case.get("classname"), case.get("name"), message[:300]))
    if code != 0 or failures or root is None:
        print("[失敗] %s：%d件中 %d件が失敗、終了コード %s" % (label, total, len(failures), hex(code & 0xFFFFFFFF)))
        for failure in failures[:MAX_ERRORS]:
            print("  " + failure)
        if not failures:
            print("  テストの外で失敗した（クラッシュ、アサーションなど）。出力の末尾：")
            for line in log_path.read_text(encoding="utf-8", errors="replace").splitlines()[-10:]:
                print("    " + line)
        print("  ログ全体：%s" % relative(log_path))
        return False
    if total - disabled == 0:
        if test_filter:
            print("[失敗] %s：%s に当てはまるテストがない" % (label, test_filter))
            return False
        print("[注意] %s：テストが1件もない" % label)
        return True
    note = "（無効 %d件）" % disabled if disabled else ""
    print("[成功] %s：%d件%s" % (label, total - disabled, note))
    return True


def run_tests(targets, config, include_gpu, test_filter=None):
    ok = True
    for name in [t for t in targets if is_test(t)]:
        if name in KNOWN["test_exclude"]:
            print("[除外] テスト %s：%s" % (name, KNOWN["test_exclude"][name]))
        elif name in KNOWN["gpu_tests"] and not include_gpu:
            print("[除外] テスト %s：GPU が必要" % name)
        else:
            ok = run_test(name, config, test_filter) and ok
    return ok


def check(base):
    ok = True
    commands = [
        ("フォーマット", ["format_code.py", "--check", "--base", base]),
        ("規約・設計の規則", ["check_rules.py"]),
        ("文書", ["check_docs.py"]),
        ("スクリプトのテスト", ["-m", "unittest", "discover", "-q", "-s", str(CI_DIR / "tests")]),
    ]
    for title, command in commands:
        result = subprocess.run([sys.executable, *command], cwd=CI_DIR, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, env=dict(os.environ, PYTHONUTF8="1"))
        print("[%s] %s" % ("成功" if result.returncode == 0 else "失敗", title))
        output = result.stdout.decode("utf-8", "replace").strip()
        if output and (result.returncode != 0 or title == "規約・設計の規則"):
            print("\n".join("  " + line for line in output.splitlines()))
        ok = ok and result.returncode == 0
    return ok


def record_build_time(config, seconds):
    path = OUTPUT_DIR / "build_times.csv"
    is_new = not path.exists()
    with open(path, "a", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        if is_new:
            writer.writerow(["date", "commit", "config", "seconds"])
        commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=REPO_DIR,
                                capture_output=True, text=True).stdout.strip()
        writer.writerow([datetime.datetime.now().isoformat(timespec="seconds"), commit, config, round(seconds, 1)])


def run(args):
    if args.command == "check":
        return check(args.base)
    if args.command == "format":
        return subprocess.run([sys.executable, "format_code.py", "--base", args.base], cwd=CI_DIR).returncode == 0

    nightly = args.command == "nightly"
    ok = check(args.base) if args.command in ("pr", "nightly") else True
    if nightly and BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    if not configure():
        return False
    targets = select_targets(args.targets)
    if targets is None:
        return False
    if args.command == "test" and not args.targets:
        targets = [t for t in targets if is_test(t)]
    for config in ("Debug", "Release") if nightly else (args.config,):
        built, seconds = build_targets(targets, config)
        if not built:
            ok = False
            continue
        if nightly:
            record_build_time(config, seconds)
        if args.command != "build":
            ok = run_tests(targets, config, nightly, args.filter) and ok
    return ok


def main():
    setup_output()
    parser = argparse.ArgumentParser(prog="ci.bat", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", nargs="?", default="pr",
                        choices=["pr", "nightly", "check", "format", "build", "test"])
    parser.add_argument("targets", nargs="*", help="build・test で使うターゲット")
    parser.add_argument("--config", default="Debug", choices=["Debug", "Optimize", "Release"])
    parser.add_argument("--filter", help="実行するテスト（GoogleTest のフィルタ）")
    parser.add_argument("--base", default="HEAD", help="フォーマットの確認で、変更の比較元にするコミット")
    args = parser.parse_args()
    if args.targets and args.command not in ("build", "test"):
        parser.error("ターゲットは build と test でだけ指定できる")

    # テストがクラッシュしても、ダイアログを出して止まらないようにする（子プロセスに引き継がれる）
    ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002 | 0x8000)
    ok = run(args)
    print("結果：%s" % ("成功" if ok else "失敗"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
