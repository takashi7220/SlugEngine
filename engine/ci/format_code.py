"""C++ の整形。変更した行だけを clang-format にかけ、既存のコードの差分を増やさない。

使い方：
  python format_code.py [--check] [--base <コミット>] [ファイル ...]
ファイルを省略すると、base（既定は HEAD）から変更したファイルをすべて対象にする。
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

from common import CI_DIR, ENGINE_DIR, REPO_DIR, git, is_own_cpp, relative, setup_output


def find_clang_tool(name):
    program_files = os.environ.get("ProgramFiles", r"C:\Program Files")
    found = glob.glob(os.path.join(
        program_files, "Microsoft Visual Studio", "18", "*", "VC", "Tools", "Llvm", "x64", "bin", name + ".exe"))
    if not found:
        raise RuntimeError("%s が見つからない。Visual Studio 2026 に clang のコンポーネントを入れる" % name)
    return found[0]


def is_target(rel):
    skip = json.loads((CI_DIR / "known_issues.json").read_text(encoding="utf-8"))["format_skip"]
    return is_own_cpp(rel) and rel not in skip and (REPO_DIR / rel).is_file()


def changed_files(base):
    tracked = git("diff", "--name-only", "--diff-filter=d", base, "--", "engine/libs", "engine/tests")
    untracked = git("ls-files", "--others", "--exclude-standard", "--", "engine/libs", "engine/tests")
    return sorted({f for f in (tracked + untracked).splitlines() if f})


def changed_lines(rel, base):
    """変更した行の範囲。新しいファイルなら None（全体が対象）。"""
    if not git("ls-tree", "--name-only", base, "--", rel).strip():
        return None
    ranges = []
    for match in re.finditer(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@", git("diff", "-U0", base, "--", rel), re.MULTILINE):
        start, count = int(match.group(1)), int(match.group(2) or 1)
        if count > 0:
            ranges.append((start, start + count - 1))
    return ranges


def format_file(rel, base, check):
    """整形する。整形が必要だった（check のときは必要な）なら True。"""
    ranges = changed_lines(rel, base)
    if ranges == []:
        return False
    command = [find_clang_tool("clang-format"), "--style=file:" + str(ENGINE_DIR / ".clang-format")]
    command += ["--lines=%d:%d" % r for r in ranges or []]
    path = REPO_DIR / rel
    before = path.read_bytes()
    result = subprocess.run(command + ["--assume-filename=" + str(path)], input=before, capture_output=True)
    if result.returncode != 0:
        raise RuntimeError("clang-format: " + result.stderr.decode("utf-8", "replace").strip())
    if result.stdout == before:
        return False
    if not check:
        path.write_bytes(result.stdout)
    return True


def main():
    setup_output()
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="書き換えずに、整形が必要なファイルを表示する")
    parser.add_argument("--base", default="HEAD")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()

    targets = [relative(f) for f in args.files] if args.files else changed_files(args.base)
    dirty = [f for f in targets if f and is_target(f) and format_file(f, args.base, args.check)]
    for rel in dirty:
        print("%s：%s" % ("整形が必要" if args.check else "整形した", rel))
    if args.check and dirty:
        print("engine\\ci\\ci.bat format で直せる")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
