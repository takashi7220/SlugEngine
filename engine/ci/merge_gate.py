"""自動で取り込んでよい差分かを判定する（ADR 0031）。AIの報告は使わず、コミットの差分だけを見る。

判断に迷う差分は、取り込まない側に倒す。止めても、人が見て取り込めばよい。
"""
import json
import re

import common
from common import CI_DIR, git, is_own_cpp

MAX_FILES = 2
MAX_LINES = 30

# 誤った修正でもテストが通ることがある領域（並行処理、オブジェクトの寿命、メモリ管理、保存形式）
DANGEROUS = re.compile(r"^engine/libs/core/(public/core|private)/"
                       r"(task|thread|tick|memory|object|service|window|serialize)/", re.IGNORECASE)

UNIT_TEST = re.compile(r"^engine/tests/unit/([^/]+)/")
TEST_CASE = re.compile(r"^([ \t]*)TEST(?:_F)?\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.MULTILINE)
# 既存のテストを動かなくする書き方
DISABLING = re.compile(r"\bDISABLED_|\bGTEST_SKIP\b|^\s*#\s*(if|ifdef|ifndef|elif|else|endif|define|undef)\b|/\*")

# ci.py の出力のうち、テストが実際に動いて失敗した証拠。失敗の件数、時間切れ、テストの途中でのクラッシュ
TEST_FAILED = re.compile(r"^\[失敗\] テスト [^\n]*：(?:\d+件中 [1-9]\d*件が失敗|\d+秒で終わらない)", re.MULTILINE)
TEST_CRASHED = re.compile(r"^\[失敗\] テスト [^\n]*件が失敗.*\[ RUN +\] (?!.*\[ +(?:OK|PASSED) +\])", re.MULTILINE | re.DOTALL)

COMMENT_OR_LITERAL = re.compile(
    r"//[^\n]*|/\*.*?\*/|R\"(\w*)\(.*?\)\1\"|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])+'", re.DOTALL)
DIRECTIVE = re.compile(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", re.MULTILINE)
TEMPLATE = re.compile(r"\btemplate\s*<[^<>]*(?:<[^<>]*>[^<>]*)*>")
NOT_FUNCTION = re.compile(r"\b(class|struct|union|enum|namespace|concept|requires)\b")


def is_function(statement):
    """{ の前の文が、関数の定義の頭か。"""
    statement = re.sub(r"\boperator\s*[^\s\w(]+", "operator", TEMPLATE.sub(" ", statement))
    if "(" not in statement or NOT_FUNCTION.search(statement):
        return False
    previous = None
    while previous != statement:
        previous, statement = statement, re.sub(r"\([^()]*\)", " ", statement)
    return "=" not in statement


def declarations(text):
    """ヘッダから、コメントと関数の本体を除いたもの。波括弧の対応が取れなければ None。"""
    text = COMMENT_OR_LITERAL.sub(
        lambda m: " " if m.group().startswith("/") else " L%s " % m.group().encode("utf-8").hex(), text)
    kept = [" ".join(d.split()) for d in DIRECTIVE.findall(text)] + ["\n"]
    statement, depth, body = "", 0, 0
    for c in DIRECTIVE.sub(" ", text):
        if body:
            body += (c == "{") - (c == "}")
            continue
        in_parentheses = statement.count("(") != statement.count(")")
        if c == "{" and not in_parentheses and is_function(statement):
            kept.append("{}")
            statement, body = "", 1
            continue
        if c in "{};" and not in_parentheses:
            depth += (c == "{") - (c == "}")
            statement = ""
            if depth < 0:
                return None
        else:
            statement += c
        kept.append(c)
    return None if body or depth else " ".join("".join(kept).split())


def test_cases(text):
    """{テスト名: 本文}。本文は、TEST と同じ字下げの } まで。"""
    found = {}
    for m in TEST_CASE.finditer(text):
        end = re.compile(r"^%s\}[ \t]*$" % re.escape(m.group(1)), re.MULTILINE).search(text, m.end())
        found["%s.%s" % m.group(2, 3)] = text[m.start():end.end() if end else len(text)]
    return found


def library_of(path):
    """engine/libs/ のファイルが属するライブラリ。"""
    folders = path.split("/")
    for i, folder in enumerate(folders):
        if folder in ("public", "private"):
            return folders[i - 1]
    return folders[2]


class Change:
    """base から HEAD までの、1つのファイルの変更。"""

    def __init__(self, base, status, path):
        self.path, self.status = path, status
        self.old = "" if status == "A" else git("show", "%s:%s" % (base, path))
        self.new = "" if status == "D" else git("show", "HEAD:" + path)
        diff = git("diff", "--no-renames", "-U0", base, "HEAD", "--", ":(literal)" + path)
        lines = [l for hunk in re.split(r"^@@[^\n]*\n", diff, flags=re.MULTILINE)[1:] for l in hunk.splitlines()]
        self.added = [l[1:] for l in lines if l.startswith("+")]
        self.deleted = [l[1:] for l in lines if l.startswith("-")]


def changes(base):
    fields = git("diff", "--name-status", "--no-renames", "-z", base, "HEAD").split("\0")
    return list(zip(fields[0::2], fields[1::2]))


def check_test(change):
    """テストのファイルの変更のうち、認めないもの。"""
    if change.deleted or change.status == "D":
        return "既存のテストを変更・削除している：%s" % change.path
    new = test_cases(change.new)
    if any(new.get(name) != body for name, body in test_cases(change.old).items()):
        return "既存のテストの中身を変えている：%s" % change.path
    if any(DISABLING.search(line) for line in change.added):
        return "テストを無効にできる書き方を追加している：%s" % change.path
    return None


def inspect(base, known):
    """差分だけで分かる判定。(取り込まない理由, 直したファイル, テストのターゲット, 追加したテスト) を返す。"""
    found = changes(base)
    other = [path for _, path in found if not is_own_cpp(path)
             or not (path.startswith("engine/libs/") or UNIT_TEST.match(path))]
    if other:
        return ["C++ のソースと単体テスト以外を変えている：%s" % "、".join(other)], [], None, []

    files = [Change(base, status, path) for status, path in found]
    tests = [c for c in files if UNIT_TEST.match(c.path)]
    sources = [c for c in files if c not in tests]
    reasons = [reason for reason in map(check_test, tests) if reason]

    dangerous = [c.path for c in sources if DANGEROUS.match(c.path)]
    if dangerous:
        reasons.append("危険な領域のファイルを変えている：%s" % "、".join(dangerous))
    lines = sum(len(c.added) + len(c.deleted) for c in sources)
    if len(sources) > MAX_FILES or lines > MAX_LINES:
        reasons.append("変更が大きい：%dファイル、%d行（上限は %dファイル、%d行）" % (
            len(sources), lines, MAX_FILES, MAX_LINES))
    for c in sources:
        if "/public/" in c.path:
            before, after = declarations(c.old), declarations(c.new)
            if before is None or before != after:
                reasons.append("公開 API の宣言が変わっているか、変わっていないことを確かめられない：%s" % c.path)

    libraries = {library_of(c.path) for c in sources}
    if len(libraries) != 1:
        reasons.append("変えたライブラリが1つではない：%s" % ("、".join(sorted(libraries)) or "なし"))
        return reasons, sources, None, []
    library = libraries.pop()
    target = library + "_unit"
    names = sorted({name for c in tests if UNIT_TEST.match(c.path).group(1) == library
                    for name in set(test_cases(c.new)) - set(test_cases(c.old))})
    if not names:
        reasons.append("変えたライブラリの単体テストに、TEST・TEST_F の追加がない")
    excluded = {library, target} & ({*known["build_exclude"], *known["test_exclude"], *known["gpu_tests"]})
    if excluded:
        reasons.append("CI の対象から外れている：%s" % "、".join(sorted(excluded)))
    return reasons, sources, target, names


def check_tests_detect_bug(base, sources, target, names, run_ci):
    """追加したテストが、修正後に成功し、修正前のコードで失敗することを確かめる。取り込まない理由か None を返す。"""
    test = ("test", target, "--filter", ":".join(names))
    passed, log = run_ci(*test)
    count = re.search(r"^\[成功\] テスト [^\n]*：(\d+)件", log, re.MULTILINE)
    if not passed or not count or int(count.group(1)) != len(names):
        return "追加したテストが、修正後のコードですべて成功することを確かめられない"
    try:
        for c in sources:
            if c.status == "A":
                (common.REPO_DIR / c.path).unlink()
            else:
                git("checkout", "--quiet", base, "--", ":(literal)" + c.path)
        if not run_ci("build", target)[0]:
            return "追加したテストを、修正前のコードでビルドできない"
        passed, log = run_ci(*test)
    finally:
        git("reset", "--quiet", "--hard", "HEAD")
    if passed:
        return "追加したテストが、修正前のコードでも成功する"
    if not TEST_FAILED.search(log) and not TEST_CRASHED.search(log):
        return "修正前のコードで、追加したテストが実行されて失敗したことを確かめられない"
    return None


def check(base, run_ci):
    """自動で取り込まない理由の一覧。空なら取り込んでよい。作業フォルダは、HEAD と同じ状態で呼ぶ。

    run_ci は ci.py の引数を受け取り、(成否, 出力) を返す。
    """
    known = json.loads((CI_DIR / "known_issues.json").read_text(encoding="utf-8"))
    reasons, sources, target, names = inspect(base, known)
    if reasons:
        return reasons  # 時間のかかるビルドをしない
    reason = check_tests_detect_bug(base, sources, target, names, run_ci)
    return [reason] if reason else []
