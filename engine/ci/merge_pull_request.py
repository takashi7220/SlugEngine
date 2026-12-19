"""auto-ai ラベルから作ったプルリクエストを、CI の後に取り込む（ADR 0031）。.github/workflows/ci.yml から呼ぶ。

差分の条件（merge_gate.py）は、CI を起動する前に github_agent.py が確かめている。
ここでは、その後に状態が変わっていないことを確かめて取り込む。
"""
import os
import re
import sys
import time
import urllib.error

from common import setup_output
from github_agent import AUTO_LABEL, GitHub

MERGE_TRIES = 4
RETRY_SECONDS = 15


def merge(api, repository, number, sha, ci_result):
    """(取り込んだか, 取り込まなかった理由) を返す。CI をやり直すときは、どちらもない。"""
    if ci_result != "success":
        return False, "CI が成功しなかった（%s）" % ci_result
    pull = api.call("GET", "/pulls/%d" % number)
    branch, default = pull["head"]["ref"], pull["base"]["repo"]["default_branch"]
    issue = re.fullmatch(r"claude/issue-(\d+)", branch)
    if (not issue or pull["state"] != "open" or pull["base"]["ref"] != default
            or (pull["head"]["repo"] or {}).get("full_name") != repository):
        return False, "自動で取り込む対象のプルリクエストではない"
    if pull["head"]["sha"] != sha:
        return False, "CI を起動した後に、ブランチが変わった"
    labels = api.call("GET", "/issues/%s" % issue.group(1))["labels"]
    if AUTO_LABEL not in [label["name"] for label in labels]:
        return False, "issue #%s から %s ラベルが外された" % (issue.group(1), AUTO_LABEL)

    # ほかの変更が先に取り込まれていたら、合わせた状態でビルドとテストをやり直す
    comparison = api.call("GET", "/compare/%s...%s" % (default, sha))
    if comparison["behind_by"] > 0:
        latest = comparison["base_commit"]["sha"]
        try:
            api.call("POST", "/merges", {"base": branch, "head": latest})
            api.call("POST", "/actions/workflows/ci.yml/dispatches", {
                "ref": branch, "inputs": {"base": latest, "merge": str(number)}})
        except urllib.error.HTTPError as error:
            return False, "%s の最新の変更と合わせられなかった（HTTP %d）" % (default, error.code)
        return False, None

    for i in range(MERGE_TRIES):
        try:
            # sha を指定し、確かめたコミット以外を取り込まない
            api.call("PUT", "/pulls/%d/merge" % number, {"sha": sha, "merge_method": "merge"})
            break
        except urllib.error.HTTPError as error:
            # CI の結果が必須チェックに反映されるまで、405 が返ることがある
            if error.code != 405 or i == MERGE_TRIES - 1:
                return False, "GitHub が取り込みを拒否した（HTTP %d）" % error.code
            time.sleep(RETRY_SECONDS)
    # 本文に「Closes #番号」があっても、GITHUB_TOKEN での取り込みでは issue が閉じないことがある
    for title, method, path, body in (
            ("ブランチを消せなかった", "DELETE", "/git/refs/heads/" + branch, None),
            ("issue を閉じられなかった", "PATCH", "/issues/" + issue.group(1),
             {"state": "closed", "state_reason": "completed"})):
        try:
            api.call(method, path, body)
        except urllib.error.HTTPError as error:
            print("%s（HTTP %d）" % (title, error.code))
    return True, None


def main():
    setup_output()
    repository, number = os.environ["GITHUB_REPOSITORY"], int(os.environ["PULL_REQUEST"])
    api = GitHub(repository, os.environ["GITHUB_TOKEN"])
    try:
        merged, reason = merge(api, repository, number, os.environ["GITHUB_SHA"], os.environ["CI_RESULT"])
    except Exception as error:
        print("%s: %s" % (type(error).__name__, error))
        merged, reason = False, "処理に失敗した（%s）" % type(error).__name__
    if reason:
        run = "https://github.com/%s/actions/runs/%s" % (repository, os.environ.get("GITHUB_RUN_ID", ""))
        api.call("POST", "/issues/%d/comments" % number, {
            "body": "自動で取り込みませんでした。人が確認してください。\n\n- %s\n\n[実行のログ](%s)" % (reason, run)})
    print("結果：%s" % ("取り込んだ" if merged else reason or "最新の変更と合わせて、CI をやり直す"))
    return 1 if reason else 0


if __name__ == "__main__":
    sys.exit(main())
