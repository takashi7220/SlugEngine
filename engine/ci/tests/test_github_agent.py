"""github_agent.py のテスト。GitHub とAIは偽物に置き換え、git は一時フォルダのリポジトリで動かす。"""
import subprocess
import sys
import tempfile
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import common
import github_agent as agent

OWNER = {"login": "owner"}
ANSWER = {"reply": "直した", "commit_message": "修正", "create_pull_request": False, "pr_title": "題", "pr_body": "本文"}


def make_event(body="@claude 直して", user=OWNER, author=OWNER):
    return {"comment": {"id": 9, "user": user, "body": body}, "repository": {"default_branch": "master"},
            "issue": {"number": 5, "title": "不具合", "body": "内容", "user": author}}


def make_label_event(label="auto-ai", sender=OWNER, author=OWNER, labels=("bug", "auto-ai"), state="open"):
    return {"label": {"name": label}, "sender": sender, "repository": {"default_branch": "master"},
            "issue": {"number": 5, "title": "不具合", "body": "内容", "user": author, "state": state,
                      "labels": [{"name": name} for name in labels]}}


class RequestTest(unittest.TestCase):
    def test_label_is_allowed_only_for_owner(self):
        self.assertTrue(agent.is_allowed(make_label_event(), "owner"))
        for event in (make_label_event("bug"), make_label_event(sender={"login": "other"}),
                      make_label_event(author={"login": "other"}), make_label_event(labels=("auto-ai",)),
                      make_label_event(state="closed")):
            self.assertFalse(agent.is_allowed(event, "owner"))

    def test_only_owner(self):
        self.assertTrue(agent.is_allowed(make_event(), "owner"))
        self.assertTrue(agent.is_allowed(make_event("@claudeこれを直して"), "owner"))
        self.assertFalse(agent.is_allowed(make_event("@claude-bot 直して"), "owner"))
        self.assertFalse(agent.is_allowed(make_event(user={"login": "other"}), "owner"))
        self.assertFalse(agent.is_allowed(make_event(author={"login": "other"}), "owner"))

    def test_other_comments_are_hidden(self):
        comments = [{"id": i, "user": {"login": name}, "body": name} for i, name in
                    enumerate(("owner", "other", agent.BOT))] + [{"id": 8, "user": None, "body": "x"}]
        found = agent.trusted_comments(comments, "owner")
        self.assertEqual([c["id"] for c in found], [0, 2])
        event = make_event()
        prompt = agent.build_prompt(event["issue"], found, event["comment"], "claude/issue-5", False)
        self.assertIn("@claude 直して", prompt)
        self.assertNotIn("other", prompt)

    def test_environment_has_no_token(self):
        env = agent.child_environment({"GITHUB_TOKEN": "t", "GH_TOKEN": "t", "ACTIONS_RUNTIME_TOKEN": "t", "PATH": "p"})
        self.assertEqual(env["PATH"], "p")
        self.assertNotIn("t", env.values())

    def test_forbidden_paths(self):
        bad = [".github/workflows/a.yml", ".claude/settings.json", "engine/ci/guard.py", "engine/thirdparty/a.h"]
        self.assertEqual(agent.forbidden_paths(bad + ["engine/libs/core/private/win/A.cpp", "document/a.md"]), bad)


class WorkTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.remote, self.repo = Path(folder.name) / "remote", Path(folder.name) / "repo"
        self.run_git("init", "-q", "--bare", str(self.remote), cwd=folder.name)
        self.run_git("symbolic-ref", "HEAD", "refs/heads/master", cwd=self.remote)
        self.run_git("clone", "-q", str(self.remote), str(self.repo), cwd=folder.name)
        self.run_git("checkout", "-q", "-B", "master")
        (self.repo / "a.txt").write_text("old")
        self.run_git("add", "-A")
        self.run_git("-c", "user.name=a", "-c", "user.email=a@example.com", "commit", "-qm", "first")
        self.run_git("push", "-q", "origin", "master")
        self.api = mock.Mock()
        self.api.list.return_value = []
        self.api.call.side_effect = lambda method, path, body=None: [] if method == "GET" else {"number": 7}
        for patcher in (mock.patch.object(common, "REPO_DIR", self.repo), mock.patch.object(agent, "REPO_DIR", self.repo),
                        mock.patch.object(agent, "push", self.push)):
            patcher.start()
            self.addCleanup(patcher.stop)

    def run_git(self, *args, cwd=None):
        return subprocess.run(["git", *args], cwd=cwd or self.repo, check=True, capture_output=True,
                              encoding="utf-8").stdout

    def push(self, _repository, branch, _token):
        self.run_git("push", "-q", "origin", "HEAD:refs/heads/" + branch)

    def work(self, changes, passed=True, is_pr=False, event=None, **answer):
        event = event or make_event()
        if is_pr:
            event["issue"]["pull_request"] = {}

        def claude(_prompt):
            for name, text in changes.items():
                path = self.repo / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text)
            return dict(ANSWER, **answer)
        with mock.patch.object(agent, "run_claude", claude), \
                mock.patch.object(agent, "run_check", return_value=(passed, "log")):
            return agent.work(event, self.api, "owner/repo", "token")

    def branches(self):
        return self.run_git("--git-dir", str(self.remote), "branch", "--format=%(refname:short)").split()

    def created(self):
        return [c.args[2] for c in self.api.call.call_args_list if c.args[:2] == ("POST", "/pulls")]

    def test_only_given_token_is_used(self):
        self.run_git("config", "credential.helper", "!f() { echo username=saved; echo password=saved; }; f")
        result = agent.git_with_token(["credential", "fill"], "secret", input=b"protocol=https\nhost=github.com\n\n")
        self.assertIn(b"username=x-access-token", result.stdout)
        self.assertIn(b"password=secret", result.stdout)

    def started_ci(self):
        return [c.args[2] for c in self.api.call.call_args_list if c.args[1].endswith("/ci.yml/dispatches")]

    def test_question_changes_nothing(self):
        self.assertEqual(self.work({}), "直した")
        self.assertEqual(self.started_ci(), [])
        self.assertEqual(self.branches(), ["master"])

    def test_change_is_pushed_without_pull_request(self):
        (self.repo / "leftover.txt").write_text("x")
        reply = self.work({"a.txt": "new", "日本語.txt": "b"})
        files = self.run_git("--git-dir", str(self.remote), "ls-tree", "--name-only", "-z", "claude/issue-5")
        self.assertEqual(sorted(files.strip("\0").split("\0")), ["a.txt", "日本語.txt"])
        self.assertIn("compare/master...claude/issue-5", reply)
        self.assertEqual(self.created(), [])
        self.assertEqual(self.started_ci(), [])

    def test_pull_request_when_asked(self):
        self.assertIn("#7", self.work({"a.txt": "new"}, create_pull_request=True))
        self.assertFalse(self.created()[0]["draft"])
        self.assertIn("Closes #5", self.created()[0]["body"])
        base = self.run_git("rev-parse", "origin/master").strip()
        self.assertEqual(self.started_ci(), [{"ref": "claude/issue-5", "inputs": {"base": base}}])

    def test_push_to_pull_request_starts_ci(self):
        self.run_git("push", "-q", "origin", "master:refs/heads/feature")
        pull = {"head": {"ref": "feature", "repo": {"full_name": "owner/repo"}}, "base": {"ref": "master"},
                "state": "open"}
        self.api.call.side_effect = lambda method, path, body=None: pull if method == "GET" else None
        self.work({"a.txt": "new"}, is_pr=True)
        self.assertEqual([c["ref"] for c in self.started_ci()], ["feature"])

    def test_ci_failure_is_reported(self):
        def call(method, path, body=None):
            if path.endswith("/dispatches"):
                raise urllib.error.HTTPError(path, 403, "", None, None)
            return [] if method == "GET" else {"number": 7}
        self.api.call.side_effect = call
        reply = self.work({"a.txt": "new"}, create_pull_request=True)
        self.assertIn("#7", reply)
        self.assertIn("CI を起動できませんでした（403）", reply)

    def test_failed_check_makes_draft(self):
        self.assertIn("失敗", self.work({"a.txt": "new"}, passed=False, create_pull_request=True))
        self.assertTrue(self.created()[0]["draft"])

    def test_pull_request_for_existing_branch(self):
        self.work({"a.txt": "new"})
        self.assertIn("#7", self.work({}, create_pull_request=True))

    def work_by_label(self, changes, reasons=(), passed=True):
        with mock.patch.object(agent.merge_gate, "check", return_value=list(reasons)) as self.gate:
            return self.work(changes, passed, event=make_label_event())

    def comments(self):
        return [c.args[2]["body"] for c in self.api.call.call_args_list if c.args[1] == "/issues/7/comments"]

    def test_label_starts_ci_with_merge(self):
        self.assertIn("自動で取り込みます", self.work_by_label({"a.txt": "new"}))
        base = self.run_git("rev-parse", "origin/master").strip()
        self.assertEqual(self.gate.call_args.args[0], base)
        self.assertEqual(len(self.created()), 1)
        self.assertEqual(self.started_ci(), [{"ref": "claude/issue-5", "inputs": {"base": base, "merge": "7"}}])
        self.assertEqual(self.comments(), [])

    def test_label_does_not_merge_when_gate_refuses(self):
        self.assertIn("確認してください", self.work_by_label({"a.txt": "new"}, ["変更が大きい"]))
        self.assertNotIn("merge", self.started_ci()[0]["inputs"])
        self.assertIn("変更が大きい", self.comments()[0])

    def test_label_does_not_merge_when_check_fails(self):
        self.work_by_label({"a.txt": "new"}, passed=False)
        self.gate.assert_not_called()
        self.assertTrue(self.created()[0]["draft"])
        self.assertNotIn("merge", self.started_ci()[0]["inputs"])

    def test_label_does_not_merge_when_gate_crashes(self):
        with mock.patch.object(agent.merge_gate, "check", side_effect=RuntimeError("x")):
            self.work({"a.txt": "new"}, event=make_label_event())
        self.assertNotIn("merge", self.started_ci()[0]["inputs"])
        self.assertIn("RuntimeError", self.comments()[0])

    def test_label_without_change_only_replies(self):
        self.assertEqual(self.work_by_label({}), "直した")
        self.assertEqual(self.created() + self.started_ci(), [])

    def test_harness_change_is_not_pushed(self):
        with self.assertRaises(agent.AgentError):
            self.work({"a.txt": "new", "engine/ci/guard.py": "x"})
        self.assertEqual(self.branches(), ["master"])


if __name__ == "__main__":
    unittest.main()
