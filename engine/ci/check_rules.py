"""設計の規則とコーディング規約のうち、機械で確かめられるものを調べる。

依存の規則は document/program/project_design.md 3章の表を正本として読み取る。
導入前からある違反は rules_baseline.json に件数で記録し、それを超えた分だけを失敗にする。

使い方：
  python check_rules.py [ファイル ...]        ファイルを省略すると全体を調べる
  python check_rules.py --update-baseline     違反を直した後に、記録を今の件数まで減らす
"""
import argparse
import json
import re
import sys
from collections import defaultdict

from common import CI_DIR, CPP_SUFFIXES, DESIGN_DOC, ENGINE_DIR, REPO_DIR, is_console_path, relative, setup_output

BASELINE_PATH = CI_DIR / "rules_baseline.json"
LAYERS = ["数学", "コア", "モジュール", "グラフィックス", "ゲームエンジン", "アプリケーション"]
BASE_LIBRARIES = {"core", "math"}
PLATFORM_FOLDERS = r"/(win|xbox|ps5|switch2)/"

# public/ に出してはいけないヘッダ（OS・グラフィックスAPI・外部ライブラリ）
HIDDEN_HEADERS = re.compile(
    r"^(windows|windowsx|winuser|winbase|d3d\w*|dxgi\w*|dxc\w*|xinput|xaudio2|wrl(/.*)?|winrt/.*|slang[\w-]*"
    r"|mimalloc[\w-]*|glm/.*|gtest/.*|grpc\w*/.*|tiny_gltf)(\.h|\.hpp)?$", re.IGNORECASE)

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.MULTILINE)
EXCEPTION = re.compile(r"\b(throw|try|catch|SLUG_THROW_EXCEPTION)\b")


class Violation:
    def __init__(self, rule, path, line, message):
        self.rule, self.path, self.line, self.message = rule, path, line, message

    def __str__(self):
        return "%s:%d: [%s] %s" % (self.path, self.line, self.rule, self.message)


def load_dependency_table(text):
    """設計の文書の表から {ライブラリ: (層の番号, 直接の依存先)} を作る。"""
    table = {}
    for row in re.finditer(r"^\| (\S+) \| `(\w+)` \| [^|]* \| ([^|]*) \|$", text, re.MULTILINE):
        layer, name, deps = row.groups()
        if layer in LAYERS:
            table[name] = (LAYERS.index(layer), set(re.findall(r"`(\w+)`", deps)))
    if not table:
        raise RuntimeError("%s から依存関係の表を読み取れない" % DESIGN_DOC)
    return table


def strip_comments_and_strings(text):
    """コメントと文字列の中身を、行番号を保ったまま空白にする。"""
    pattern = r'//[^\n]*|/\*.*?\*/|R"([^(\s]*)\(.*?\)\1"|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\''
    return re.sub(pattern, lambda m: re.sub(r"[^\n]", " ", m.group()), text, flags=re.DOTALL)


def line_of(text, position):
    return text.count("\n", 0, position) + 1


def check_source(rel, text, table, private_files):
    """engine/libs のソース1つを調べる。"""
    match = re.match(r"engine/libs/(?:(?:module|graphics|engine)/)?(\w+)/(public|private)/(.+)$", rel)
    if not match:
        return []
    library, scope, _ = match.groups()
    found = []

    def add(rule, position, message):
        found.append(Violation(rule, rel, line_of(text, position), message))

    code = strip_comments_and_strings(text)
    for m in EXCEPTION.finditer(code):
        add("no-exception", m.start(), "例外を使わない（%s）" % m.group())

    if rel.endswith((".hpp", ".h")) and text.strip() and not re.search(r"^\s*#\s*pragma\s+once\b", code, re.MULTILINE):
        add("pragma-once", 0, "#pragma once がない")
    if scope == "public" and re.search(PLATFORM_FOLDERS, rel):
        add("platform-in-public", 0, "プラットフォーム固有のコードは private/ に置く")

    for m in INCLUDE.finditer(text):
        # コメントアウトした行を除く
        if not code[m.start():m.end()].lstrip().startswith("#"):
            continue
        header = m.group(2).replace("\\", "/")
        if scope == "public" and HIDDEN_HEADERS.match(header):
            add("hidden-header", m.start(), "public/ に %s を出さない" % header)
        if m.group(1) == "<":
            continue
        owner = private_files.get(header, set())
        if "/private/" in header or (owner and library not in owner):
            add("private-include", m.start(), "ほかのライブラリの private/ をインクルードしない：%s" % header)
        target = header.split("/")[0]
        if target == library or target not in table or library not in table:
            continue
        allowed = table[library][1] | {b for b in BASE_LIBRARIES if table[b][0] < table[library][0]}
        if target not in allowed:
            add("dependency", m.start(),
                "%s は %s に依存できない（project_design.md 3章の表にない）" % (library, target))
    return found


def check_build_definitions(table):
    """ライブラリの CMakeLists.txt が、設計の表と合っているかを調べる。"""
    found = []
    for path in sorted((ENGINE_DIR / "libs").rglob("CMakeLists.txt")):
        text = path.read_text(encoding="utf-8-sig")
        name = re.search(r"set\(PROJECT_NAME (\w+)\)", text)
        if not name:
            continue
        rel, library = relative(path), name.group(1)
        if library not in table:
            found.append(Violation("design-table", rel, 1, "%s が project_design.md 3章の表にない" % library))
            continue
        linked = set(re.findall(r"\w+", " ".join(
            re.findall(r"target_link_libraries\(\$\{PROJECT_NAME\}([^)]*)\)", text)))) & set(table)
        for extra in sorted(linked - table[library][1]):
            found.append(Violation("design-table", rel, 1, "表にない依存：%s → %s" % (library, extra)))
        for missing in sorted(table[library][1] - linked):
            found.append(Violation("design-table", rel, 1, "宣言していない依存：%s → %s" % (library, missing)))
    return found


def check_table(table):
    """表そのものが、依存の向き・循環の規則を守っているかを調べる。"""
    found = []
    doc = relative(DESIGN_DOC)
    for library, (layer, deps) in table.items():
        for dep in sorted(deps):
            if dep not in table:
                found.append(Violation("design-table", doc, 1, "表にないライブラリへの依存：%s" % dep))
            elif table[dep][0] > layer:
                found.append(Violation("design-table", doc, 1, "下位層から上位層への依存：%s → %s" % (library, dep)))
            elif table[dep][0] > LAYERS.index("モジュール") and layer - table[dep][0] > 1:
                found.append(Violation("design-table", doc, 1, "層の飛び越し：%s → %s" % (library, dep)))

    def visit(library, trail):
        if library in trail:
            found.append(Violation("design-table", doc, 1, "循環依存：%s" % " → ".join(trail + [library])))
            return
        for dep in table.get(library, (0, ()))[1]:
            visit(dep, trail + [library])

    for library in table:
        visit(library, [])
    return found


def source_files():
    for path in sorted((ENGINE_DIR / "libs").rglob("*")):
        if path.suffix.lower() in CPP_SUFFIXES and not is_console_path(path):
            yield path


def collect_private_files(files):
    """private/ のヘッダを、インクルードに書くパスから持ち主のライブラリへ引けるようにする。"""
    result = defaultdict(set)
    public = set()
    for path in files:
        parts = path.as_posix().split("/private/", 1)
        if len(parts) == 2:
            result[parts[1]].add(parts[0].rsplit("/", 1)[1])
        else:
            public.add(path.as_posix().split("/public/", 1)[-1])
    return {k: v for k, v in result.items() if k not in public}


def count(violations):
    counts = defaultdict(int)
    for v in violations:
        counts["%s|%s" % (v.rule, v.path)] += 1
    return dict(sorted(counts.items()))


def new_violations(violations, baseline):
    """記録済みの件数を超えたファイルの違反。"""
    counts = count(violations)
    return [v for v in violations
            if counts["%s|%s" % (v.rule, v.path)] > baseline.get("%s|%s" % (v.rule, v.path), 0)]


def main():
    setup_output()
    parser = argparse.ArgumentParser()
    parser.add_argument("--update-baseline", action="store_true")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()

    table = load_dependency_table(DESIGN_DOC.read_text(encoding="utf-8"))
    files = list(source_files())
    private_files = collect_private_files(files)
    if args.files:
        wanted = {relative(f) for f in args.files}
        files = [f for f in files if relative(f) in wanted]
    violations = []
    for path in files:
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        violations += check_source(relative(path), text, table, private_files)
    if not args.files:
        violations += check_table(table) + check_build_definitions(table)

    baseline = json.loads(BASELINE_PATH.read_text(encoding="utf-8")) if BASELINE_PATH.exists() else None
    if args.update_baseline:
        counts = count(violations)
        if baseline is not None:
            # 違反を新しく認める用途に使えないよう、減らす方向にだけ更新する
            counts = {k: min(n, baseline[k]) for k, n in counts.items() if k in baseline}
        BASELINE_PATH.write_text(json.dumps(counts, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print("記録を更新した：%d件" % sum(counts.values()))
        return 0

    baseline = baseline or {}
    failures = new_violations(violations, baseline)
    for v in failures:
        print(v)
    if failures:
        print("規則の違反：%d件（記録済みの違反があるファイルは、それも含めて表示している）" % len(failures))
        return 1
    if not args.files:
        print("規則の違反なし（導入前からある違反：%d件）" % len(violations))
        if sum(baseline.values()) > len(violations):
            print("違反が減っている。check_rules.py --update-baseline で記録を減らす")
    return 0


if __name__ == "__main__":
    sys.exit(main())
