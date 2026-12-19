"""GitHub のコメントと auto-ai ラベルで頼まれた作業を、AI（Claude Code）に行わせる。.github/workflows/claude.yml から呼ぶ。

AIにはファイルの編集と ci.bat の実行だけを任せる。コミット、プッシュ、プルリクエストの作成、返信は
このスクリプトが行い、GitHub のトークンをAIに渡さない。
"""
import json
import os
import re
import shutil
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path

import guard
import merge_gate
from common import CI_DIR, REPO_DIR, git, setup_output

TRIGGER = re.compile(r"@claude(?![A-Za-z0-9_-])", re.IGNORECASE)
BOT = "github-actions[bot]"
AUTO_LABEL = "auto-ai"
BUG_LABEL = "bug"
AI_TIMEOUT_SECONDS = 2 * 60 * 60
CHECK_TIMEOUT_SECONDS = 60 * 60
MAX_LOG = 6000
MAX_REPLY = 40000

# AIの制限そのものを、コメントからの作業で変えさせない
HARNESS = (".github/", ".claude/", "engine/ci/")

ALLOWED_TOOLS = [
    "Bash(engine/ci/ci.bat)", "Bash(engine/ci/ci.bat:*)", "Bash(./engine/ci/ci.bat:*)",
    "PowerShell(engine\\ci\\ci.bat)", "PowerShell(engine\\ci\\ci.bat *)", "PowerShell(.\\engine\\ci\\ci.bat *)",
]
DENIED_TOOLS = ["Edit(%s**)" % folder for folder in HARNESS] + ["WebFetch", "WebSearch"]

AUTO_REQUEST = """この不具合を直し、テストを追加して、プルリクエストを作る。
変更は、人が確認せずに取り込まれることがある。次に従う。
- 直す前に決めることが残っていて、issue に答えがないときは、ファイルを変えずに、決めてほしいことを返信に書く
- この不具合に関係する変更だけを行う
- 追加するテストは TEST か TEST_F で書き、直す前のコードで失敗するものを必ず含める
- 既存のテストを変えない。直すには変える必要があるときは、変えたうえで理由を返信に書く（取り込みは人が判断する）"""

RESULT_SCHEMA = {
    "type": "object",
    "properties": {
        "reply": {"type": "string", "description": "コメントへの返信（日本語の Markdown）"},
        "commit_message": {"type": "string", "description": "ファイルを変えたときのコミットメッセージ。変えないときは空"},
        "create_pull_request": {"type": "boolean", "description": "プルリクエストの作成を頼まれたときだけ true"},
        "pr_title": {"type": "string"},
        "pr_body": {"type": "string"},
    },
    "required": ["reply", "commit_message", "create_pull_request", "pr_title", "pr_body"],
    "additionalProperties": False,
}


class AgentError(Exception):
    """返信に理由を書いて終える失敗。"""


class GitHub:
    def __init__(self, repository, token):
        self.base = "https://api.github.com/repos/" + repository
        self.token = token

    def call(self, method, path, body=None):
        request = urllib.request.Request(
            self.base + path, method=method,
            data=None if body is None else json.dumps(body).encode("utf-8"),
            headers={"Authorization": "Bearer " + self.token, "Accept": "application/vnd.github+json",
                     "X-GitHub-Api-Version": "2022-11-28", "User-Agent": "github-agent"})
        with urllib.request.urlopen(request, timeout=60) as response:
            return json.loads(response.read().decode("utf-8") or "null")

    def list(self, path):
        items, page = [], 1
        while True:
            found = self.call("GET", "%s?per_page=100&page=%d" % (path, page))
            items += found
            if len(found) < 100:
                return items
            page += 1


def is_label_event(event):
    """コメントではなく、issue に付けたラベルから起動したか。"""
    return "label" in event and "comment" not in event


def is_allowed(event, owner):
    """所有者が、自分の issue・プルリクエストに書いた依頼か。ワークフローの if と同じ条件を確かめ直す。"""
    if is_label_event(event):
        issue = event["issue"]
        return (event["label"]["name"] == AUTO_LABEL and event["sender"]["login"] == owner
                and issue["user"]["login"] == owner and issue["state"] == "open"
                and BUG_LABEL in [label["name"] for label in issue["labels"]])
    target = event.get("issue") or event.get("pull_request")
    return (event["comment"]["user"]["login"] == owner and target["user"]["login"] == owner
            and TRIGGER.search(event["comment"]["body"] or "") is not None)


def trusted_comments(comments, owner):
    """所有者とこの仕組みが書いたコメントだけを残す。ほかの人の文章は、AIへの指示になりうるため渡さない。"""
    return [c for c in comments if (c.get("user") or {}).get("login") in (owner, BOT)]


def build_prompt(target, comments, request, branch, is_pr):
    """AIに渡す依頼文。"""
    lines = [
        "GitHub の%s #%d で作業を頼まれた。" % ("プルリクエスト" if is_pr else " issue", target["number"]),
        "最初に document/program/github_ai.md の「AIの作業手順」を読み、それに従う。",
        "作業ブランチ %s はチェックアウト済み。" % branch,
        "", "# タイトル", target["title"], "", "# 本文", target.get("body") or "（なし）",
        "", "# これまでのコメント",
    ]
    for comment in comments:
        if comment["id"] != request["id"]:
            place = "（%s）" % comment["path"] if comment.get("path") else ""
            lines += ["## %s%s" % (comment["user"]["login"], place), comment["body"] or "", ""]
    lines += ["# 今回の依頼", request["body"]]
    if request.get("path"):
        lines += ["", "依頼の対象：%s の %s 行目" % (request["path"], request.get("line") or request.get("original_line")),
                  "```diff", request.get("diff_hunk") or "", "```"]
    return "\n".join(lines)


def find_claude():
    """claude を起動するコマンド。npm 版の claude.cmd は引数の引用符を壊すため、node から直接起動する。"""
    exe = shutil.which("claude.exe")
    if exe:
        return [exe]
    script = shutil.which("claude.cmd")
    node = shutil.which("node")
    if script and node:
        cli = Path(script).parent / "node_modules" / "@anthropic-ai" / "claude-code" / "cli.js"
        if cli.is_file():
            return [node, str(cli)]
    raise AgentError("ランナーのPCで claude が見つからない。")


def child_environment(environ):
    """AIとビルドに渡す環境変数。GitHub のトークンと、ワークフローを操作するファイルの場所を除く。"""
    hidden = ("GITHUB_TOKEN", "GH_TOKEN", "GITHUB_ENV", "GITHUB_PATH", "GITHUB_OUTPUT", "GITHUB_STEP_SUMMARY")
    env = {k: v for k, v in environ.items() if k.upper() not in hidden and not k.upper().startswith("ACTIONS_")}
    # ビルドとテストが、コマンドの既定の時間制限（2分）で止まらないようにする
    env.update(BASH_DEFAULT_TIMEOUT_MS="3000000", BASH_MAX_TIMEOUT_MS="3600000", PYTHONUTF8="1")
    return env


def run_claude(prompt):
    command = find_claude() + [
        "-p", "--output-format", "json", "--json-schema", json.dumps(RESULT_SCHEMA, ensure_ascii=False),
        # 許可していない操作は、確認する人がいないため実行されない。PC の個人設定の許可は使わない
        "--permission-mode", "acceptEdits", "--setting-sources", "project", "--strict-mcp-config",
        "--allowedTools", ",".join(ALLOWED_TOOLS), "--disallowedTools", ",".join(DENIED_TOOLS),
    ]
    try:
        result = subprocess.run(command, cwd=REPO_DIR, env=child_environment(os.environ), input=prompt.encode("utf-8"),
                                capture_output=True, timeout=AI_TIMEOUT_SECONDS)
    except subprocess.TimeoutExpired:
        raise AgentError("AIの作業が %d分で終わらなかった。" % (AI_TIMEOUT_SECONDS // 60))
    try:
        output = json.loads(result.stdout.decode("utf-8"))
    except ValueError:
        output = {}
    answer = output.get("structured_output")
    if result.returncode != 0 or output.get("is_error") or not answer:
        # 公開のログに残るため、PC の情報を含みうる出力の全体は書かない
        raise AgentError("AIの作業が失敗した（終了コード %d、%s）。" % (result.returncode, output.get("subtype", "出力なし")))
    return answer


def run_ci(*args):
    """ci.bat と同じ処理を、トークンを渡さずに実行する。(成否, 出力) を返す。"""
    try:
        result = subprocess.run([sys.executable, str(CI_DIR / "ci.py"), *args], cwd=REPO_DIR,
                                env=child_environment(os.environ), stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=CHECK_TIMEOUT_SECONDS)
    except subprocess.TimeoutExpired:
        return False, "%d分で終わらなかった" % (CHECK_TIMEOUT_SECONDS // 60)
    return result.returncode == 0, result.stdout.decode("utf-8", "replace").strip()


def run_check():
    """AIの報告に頼らず、ビルドとテストを確かめる。(成否, 出力) を返す。"""
    return run_ci("pr")


def changed_paths():
    """作業で変わったファイル。サブモジュールのチェックアウトの状態は含めない。"""
    tracked = git("diff", "--name-only", "--no-renames", "--ignore-submodules=all", "-z", "HEAD")
    untracked = git("ls-files", "--others", "--exclude-standard", "-z")
    return sorted({p for p in (tracked + untracked).split("\0") if p})


def forbidden_paths(paths):
    """コメントからの作業で変えてはいけないファイル。"""
    return [p for p in paths if p.lower().startswith(HARNESS) or guard.deny_write(str(REPO_DIR / p))]


def commit(paths, message):
    # コマンドラインの長さの上限を超えないように分ける
    for i in range(0, len(paths), 100):
        git("--literal-pathspecs", "add", "-A", "--", *paths[i:i + 100])
    git("-c", "user.name=" + BOT, "-c", "user.email=41898282+github-actions[bot]@users.noreply.github.com",
        "commit", "--quiet", "-m",
        message.strip() + "\n\nCo-Authored-By: Claude <noreply@anthropic.com>")


def git_with_token(args, token, **options):
    """トークンはコマンドラインと設定ファイルに残さず、環境変数で渡す。PC に保存された認証情報は使わない。"""
    helper = '!f() { echo username=x-access-token; echo "password=$SLUG_PUSH_TOKEN"; }; f'
    return subprocess.run(
        ["git", "-c", "credential.helper=", "-c", "credential.helper=" + helper, *args], cwd=REPO_DIR,
        env=dict(os.environ, GIT_TERMINAL_PROMPT="0", SLUG_PUSH_TOKEN=token), capture_output=True, **options)


def push(repository, branch, token):
    result = git_with_token(
        ["push", "https://github.com/%s.git" % repository, "HEAD:refs/heads/" + branch], token)
    if result.returncode != 0:
        raise AgentError("ブランチ %s にプッシュできなかった。" % branch)


def remote_branch_exists(branch):
    return bool(git("for-each-ref", "refs/remotes/origin/" + branch).strip())


def prepare_branch(branch, default):
    """前の作業の残りを消し、作業ブランチに切り替える。ビルドの成果物（.gitignore の対象）は残す。"""
    start = "origin/" + default
    if remote_branch_exists(branch):
        # 取り込み済みのブランチなら、最新の既定のブランチからやり直す
        merged = subprocess.run(["git", "merge-base", "--is-ancestor", "origin/" + branch, start], cwd=REPO_DIR)
        if merged.returncode != 0:
            start = "origin/" + branch
    git("checkout", "--quiet", "--force", "--no-track", "-B", branch, start)
    git("clean", "-fdq")


def start_ci(api, branch, base, merge=None):
    """プルリクエストの CI を起動し、返信に書く行を返す。merge は、CI の後に自動で取り込むプルリクエストの番号。

    GITHUB_TOKEN のプッシュとプルリクエストの作成では、ワークフローが自動で動かない（workflow_dispatch は動く）。
    """
    inputs = {"base": git("merge-base", "origin/" + base, "HEAD").strip()}
    if merge:
        inputs["merge"] = str(merge)
    try:
        api.call("POST", "/actions/workflows/ci.yml/dispatches", {"ref": branch, "inputs": inputs})
    except urllib.error.URLError as error:
        return "CI を起動できませんでした（%s）。プルリクエストを閉じて開き直すと動きます。" % (
            getattr(error, "code", None) or type(error).__name__)
    return "CI を起動しました。" + ("成功したら、自動で取り込みます。" if merge else "")


def hold_merge(api, pull, base, passed):
    """自動で取り込んでよいかを判定する。だめなら理由をプルリクエストに書き、True を返す。"""
    if passed:
        try:
            reasons = merge_gate.check(git("merge-base", "origin/" + base, "HEAD").strip(), run_ci)
        except Exception as error:
            print("%s: %s" % (type(error).__name__, error))
            reasons = ["判定に失敗した（%s）" % type(error).__name__]
    else:
        reasons = ["ビルドかテストが失敗した"]
    if reasons:
        api.call("POST", "/issues/%d/comments" % pull, {
            "body": "自動で取り込む条件を満たさないため、人が確認してください。\n\n" + "\n".join("- " + r for r in reasons)})
    return bool(reasons)


def open_pull_request(api, repository, branch, default, number, is_pr, answer, passed):
    """必要ならプルリクエストを作る。(返信に書く行, プルリクエストの番号。なければ None) を返す。"""
    if is_pr:
        return "このプルリクエストのブランチ `%s` にプッシュしました。" % branch, number
    owner = repository.split("/")[0]
    existing = api.call("GET", "/pulls?state=open&head=%s:%s" % (owner, branch))
    if existing:
        return "プルリクエスト：#%d" % existing[0]["number"], existing[0]["number"]
    link = "https://github.com/%s/compare/%s...%s?expand=1" % (repository, default, branch)
    if not answer["create_pull_request"]:
        return "ブランチ：`%s`（[プルリクエストを作る](%s)）" % (branch, link), None
    body = "%s\n\nCloses #%d\n\n🤖 Generated with [Claude Code](https://claude.com/claude-code)" % (
        answer["pr_body"].strip(), number)
    try:
        created = api.call("POST", "/pulls", {
            "title": answer["pr_title"].strip() or "#%d の対応" % number, "body": body,
            "head": branch, "base": default, "draft": not passed})
    except urllib.error.HTTPError as error:
        return "プルリクエストを作れませんでした（HTTP %d。リポジトリの設定を確認）。[手で作る](%s)" % (error.code, link), None
    return "プルリクエスト：#%d%s" % (
        created["number"], "" if passed else "（ビルドかテストが失敗したため、下書き）"), created["number"]


def work(event, api, repository, token):
    """作業して、返信の本文を返す。"""
    owner, default = repository.split("/")[0], event["repository"]["default_branch"]
    is_auto = is_label_event(event)
    request = {"id": None, "body": AUTO_REQUEST} if is_auto else event["comment"]
    target = event.get("issue") or event["pull_request"]
    number = target["number"]
    is_pr = "pull_request" in event or "pull_request" in target

    branch, base = "claude/issue-%d" % number, default
    comments = api.list("/issues/%d/comments" % number)
    if is_pr:
        pull = api.call("GET", "/pulls/%d" % number)
        branch, base = pull["head"]["ref"], pull["base"]["ref"]
        if (pull["head"]["repo"] or {}).get("full_name") != repository or branch == default or pull["state"] != "open":
            raise AgentError("このリポジトリのブランチから作られた、開いているプルリクエストだけを扱える。")
        comments += api.list("/pulls/%d/comments" % number)
    comments = sorted(trusted_comments(comments, owner), key=lambda c: c["created_at"])

    prepare_branch(branch, default)
    start = git("rev-parse", "HEAD")
    answer = run_claude(build_prompt(target, comments, request, branch, is_pr))
    if git("rev-parse", "HEAD") != start:
        raise AgentError("AIが自分でコミットしたため、変更をプッシュしなかった。")

    paths = changed_paths()
    if is_auto and paths:
        answer["create_pull_request"] = True
    reply = answer["reply"].strip()[:MAX_REPLY]
    # すでにある作業ブランチから、プルリクエストだけを作る依頼
    only_pull_request = answer["create_pull_request"] and not is_pr and remote_branch_exists(branch)
    if not paths and not only_pull_request:
        return reply
    forbidden = forbidden_paths(paths)
    if forbidden:
        raise AgentError("編集禁止のファイルが変わったため、変更をプッシュしなかった：%s" % "、".join(forbidden))

    passed, log = run_check()
    if paths:
        commit(paths, answer["commit_message"].strip() or "#%d の対応" % number)
        push(repository, branch, token)
    place, pull_number = open_pull_request(api, repository, branch, default, number, is_pr, answer, passed)
    if pull_number:
        merge = None
        if is_auto:
            if hold_merge(api, pull_number, base, passed):
                place += "\n自動で取り込む条件を満たさないため、プルリクエストを確認してください。"
            else:
                merge = pull_number
        place += "\n" + start_ci(api, branch, base, merge)
    return "%s\n\n---\n%s\n\n%s" % (reply, place, format_check(passed, log))


def format_check(passed, log):
    """公開の返信に載せるため、PC のユーザー名を含むパスを隠す。"""
    log = log.replace(str(REPO_DIR), ".").replace(str(Path.home()), "~")[-MAX_LOG:]
    title = "ビルドとテスト（ci.bat pr）：%s" % ("成功" if passed else "失敗")
    return "<details%s><summary>%s</summary>\n\n```\n%s\n```\n</details>" % (
        "" if passed else " open", title, log.replace("```", "'''"))


def main():
    setup_output()
    # 作業中の変更を消すため、開発で使うフォルダでは動かさない
    workspace = os.environ.get("GITHUB_WORKSPACE")
    if os.environ.get("GITHUB_ACTIONS") != "true" or not workspace or Path(workspace).resolve() != REPO_DIR:
        print("GitHub Actions のランナーの作業フォルダでだけ実行できる")
        return 1
    token = os.environ.pop("GITHUB_TOKEN")
    repository = os.environ["GITHUB_REPOSITORY"]
    event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    if not is_allowed(event, repository.split("/")[0]):
        print("対象外の依頼")
        return 0

    api = GitHub(repository, token)
    number = (event.get("issue") or event["pull_request"])["number"]
    place = "/issues/%d" % number if is_label_event(event) else "/%s/comments/%d" % (
        "pulls" if "pull_request" in event else "issues", event["comment"]["id"])
    api.call("POST", place + "/reactions", {"content": "eyes"})
    ok = True
    try:
        body = work(event, api, repository, token)
    except AgentError as error:
        ok, body = False, "作業できませんでした。%s" % error
    except Exception as error:
        ok, body = False, "作業できませんでした（%s）。実行のログを確認してください。" % type(error).__name__
        print("%s: %s" % (type(error).__name__, error))
    run = "https://github.com/%s/actions/runs/%s" % (repository, os.environ.get("GITHUB_RUN_ID", ""))
    api.call("POST", "/issues/%d/comments" % number, {"body": "%s\n\n[実行のログ](%s)" % (body, run)})
    print("結果：%s" % ("成功" if ok else "失敗"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
