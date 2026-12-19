"""merge_gate.py と merge_pull_request.py のテスト。ビルドと GitHub は偽物に置き換え、git は一時フォルダで動かす。"""
import subprocess
import sys
import tempfile
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import common
import merge_gate
import merge_pull_request

HEADER = "engine/libs/math/public/math/Vector2.hpp"
SOURCE = "engine/libs/math/private/A.cpp"
TEST = "engine/tests/unit/math/Vector2.cpp"
OLD_HEADER = """#pragma once
struct Vector2
{
    // 足し算
    Vector2 operator+(float v, bool flag = true) const
    {
        if (flag) { return Vector2(x + v, y * v); }
        return *this;
    }
    float x = 0;
};
"""
NEW_HEADER = OLD_HEADER.replace("y * v", "y + v")
OLD_TEST = """#include <gtest/gtest.h>
TEST(Vector2, Old)
{
    EXPECT_EQ(1, 1);
}
"""
NEW_TEST = OLD_TEST + """
TEST(Vector2, AddScalar)
{
    EXPECT_EQ(1, 1);
}
"""


class DeclarationsTest(unittest.TestCase):
    def same(self, old, new):
        before = merge_gate.declarations(old)
        self.assertIsNotNone(before)
        return before == merge_gate.declarations(new)

    def test_body_and_comment_are_ignored(self):
        self.assertTrue(self.same(OLD_HEADER, NEW_HEADER))
        self.assertTrue(self.same(OLD_HEADER, OLD_HEADER.replace("足し算", "{ 加算")))
        self.assertTrue(self.same("template<class T>\nvoid F(T t = {}) { a('{'); }", "template<class T>\nvoid F(T t = {}) { b(); }"))

    def test_declaration_change_is_found(self):
        for old, new in (("float v,", "double v,"), ("= true", "= false"), ("float x = 0", "float x = 1"),
                         (") const", ")"), ("struct Vector2\n", "struct Vector3\n"), ("#pragma once", "#define A 1")):
            self.assertFalse(self.same(OLD_HEADER, OLD_HEADER.replace(old, new)), old)
        self.assertFalse(self.same("enum class E { A };", "enum class E { A, B };"))
        self.assertFalse(self.same("inline const V v = V(1) + V{2};", "inline const V v = V(1) + V{3};"))
        self.assertFalse(self.same("concept C = requires(T t) { t.a(); };", "concept C = requires(T t) { t.b(); };"))
        self.assertFalse(self.same('const char* a = "x";', 'const char* a = "y";'))

    def test_unbalanced_is_unknown(self):
        self.assertIsNone(merge_gate.declarations("struct A {"))
        self.assertIsNone(merge_gate.declarations("}"))


class GateTest(unittest.TestCase):
    KNOWN = {"build_exclude": {}, "test_exclude": {}, "gpu_tests": []}

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.repo = Path(folder.name)
        patcher = mock.patch.object(common, "REPO_DIR", self.repo)
        patcher.start()
        self.addCleanup(patcher.stop)
        self.git("init", "-q")
        self.git("config", "core.autocrlf", "false")
        self.base = self.commit({HEADER: OLD_HEADER, TEST: OLD_TEST, SOURCE: "int a;\n"})

    def git(self, *args):
        return subprocess.run(["git", *args], cwd=self.repo, check=True, capture_output=True, encoding="utf-8").stdout

    def commit(self, files):
        for name, text in files.items():
            path = self.repo / name
            if text is None:
                path.unlink()
                continue
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8", newline="\n")
        self.git("add", "-A")
        self.git("-c", "user.name=a", "-c", "user.email=a@example.com", "commit", "-qm", "x")
        return self.git("rev-parse", "HEAD").strip()

    def reasons(self, files, known=KNOWN):
        self.commit(files)
        return "\n".join(merge_gate.inspect(self.base, known)[0])

    def test_small_fix_passes(self):
        self.commit({HEADER: NEW_HEADER, TEST: NEW_TEST})
        reasons, sources, target, names = merge_gate.inspect(self.base, self.KNOWN)
        self.assertEqual((reasons, [c.path for c in sources]), ([], [HEADER]))
        self.assertEqual((target, names), ("math_unit", ["Vector2.AddScalar"]))

    def test_dangerous_folder(self):
        for path in ("public/core/memory/A.hpp", "private/tick/A.cpp", "private/window/win/A.cpp", "public/core/thread/A.hpp"):
            self.assertIn("危険な領域", self.reasons({"engine/libs/core/" + path: "int a;\n"}))

    def test_size(self):
        self.assertNotIn("変更が大きい", self.reasons({SOURCE: "int a;\n" + "int b;\n" * 30}))
        self.assertIn("変更が大きい", self.reasons({SOURCE: "int a;\n" + "int b;\n" * 31}))

    def test_number_of_files(self):
        self.assertIn("変更が大きい", self.reasons(
            {"engine/libs/math/private/%s.cpp" % name: "int a;\n" for name in "BCD"}))

    def test_one_library(self):
        self.assertIn("core、math", self.reasons({SOURCE: "int b;\n", "engine/libs/core/private/uuid/A.cpp": "int a;\n"}))
        self.assertEqual(merge_gate.library_of("engine/libs/graphics/rhi/public/rhi/A.hpp"), "rhi")

    def test_public_declaration(self):
        self.assertIn("公開 API", self.reasons({HEADER: NEW_HEADER.replace("float v,", "double v,"), TEST: NEW_TEST}))

    def test_other_files(self):
        for path in ("CLAUDE.md", "document/program/github_ai.md", "engine/tests/unit/math/CMakeLists.txt",
                     "engine/tests/smoke/a/A.cpp"):
            self.assertIn(path, self.reasons({path: "x\n"}))

    def test_existing_tests_are_protected(self):
        inserted = OLD_TEST.replace("{\n", "{\n    return;\n")
        for text in (OLD_TEST.replace("1, 1", "1, 2"), inserted, None):
            self.assertIn("既存のテスト", self.reasons({HEADER: NEW_HEADER, TEST: text}))
            self.git("reset", "-q", "--hard", self.base)
        self.assertIn("無効にできる", self.reasons({TEST: "#if 0\n" + OLD_TEST + "#endif\n"}))
        self.git("reset", "-q", "--hard", self.base)
        self.assertIn("無効にできる", self.reasons({TEST: NEW_TEST.replace("AddScalar", "DISABLED_AddScalar")}))

    def test_needs_new_test(self):
        self.assertIn("追加がない", self.reasons({HEADER: NEW_HEADER}))

    def test_excluded_library(self):
        known = dict(self.KNOWN, test_exclude={"math_unit": "理由"})
        self.assertIn("CI の対象", self.reasons({HEADER: NEW_HEADER, TEST: NEW_TEST}, known))

    def check(self, fixed=True, count=1, old_builds=True, old_passes=False, old_log="[失敗] テスト math_unit（Debug）：1件中 1件が失敗"):
        """修正後と修正前の結果を指定して判定する。ビルドのときのソースの中身も確かめる。"""
        self.commit({HEADER: NEW_HEADER, TEST: NEW_TEST, SOURCE: "int a;\n"})

        def run_ci(command, *_args):
            is_old = (self.repo / HEADER).read_text(encoding="utf-8") == OLD_HEADER
            self.assertEqual((self.repo / TEST).read_text(encoding="utf-8"), NEW_TEST)
            if command == "build":
                self.assertTrue(is_old)
                return old_builds, ""
            return (old_passes, old_log) if is_old else (fixed, "[成功] テスト math_unit（Debug）：%d件" % count)
        reasons = "\n".join(merge_gate.check(self.base, run_ci))
        self.assertEqual((self.repo / HEADER).read_text(encoding="utf-8"), NEW_HEADER)
        self.assertEqual(self.git("status", "--short"), "")
        return reasons

    def test_test_detects_bug(self):
        self.assertEqual(self.check(), "")

    def test_test_does_not_detect_bug(self):
        self.assertIn("修正前のコードでも成功", self.check(old_passes=True))

    def test_added_test_does_not_run(self):
        self.assertIn("修正後のコード", self.check(count=0))

    def test_failure_after_fix(self):
        self.assertIn("修正後のコード", self.check(fixed=False))

    def test_old_code_does_not_build(self):
        self.assertIn("ビルドできない", self.check(old_builds=False))

    def test_old_code_does_not_run(self):
        crashed = "[失敗] テスト math_unit（Debug）：0件中 0件が失敗、終了コード 0xc0000005\n"
        for log in ("[失敗] プロジェクトの生成", "[失敗] テスト math_unit（Debug）：Vector2.AddScalar に当てはまるテストがない",
                    crashed, crashed + "    [ RUN      ] Vector2.AddScalar\n    [       OK ] Vector2.AddScalar (0 ms)"):
            self.assertIn("確かめられない", self.check(old_log=log), log)
            self.git("reset", "-q", "--hard", self.base)

    def test_old_code_crashes_or_hangs_in_test(self):
        for log in ("[失敗] テスト math_unit（Debug）：0件中 0件が失敗、終了コード 0xc0000005\n    [ RUN      ] Vector2.AddScalar",
                    "[失敗] テスト math_unit（Debug）：600秒で終わらない。ログ：a.log"):
            self.assertEqual(self.check(old_log=log), "", log)
            self.git("reset", "-q", "--hard", self.base)


class MergeTest(unittest.TestCase):
    def setUp(self):
        self.pull = {"state": "open", "head": {"ref": "claude/issue-5", "sha": "s", "repo": {"full_name": "o/r"}},
                     "base": {"ref": "master", "repo": {"default_branch": "master"}}}
        self.labels, self.behind, self.errors = ["bug", "auto-ai"], 0, {}
        self.api = mock.Mock()
        self.api.call.side_effect = self.call
        patcher = mock.patch.object(merge_pull_request.time, "sleep")
        patcher.start()
        self.addCleanup(patcher.stop)

    def call(self, method, path, body=None):
        if self.errors.get(path):
            raise urllib.error.HTTPError(path, self.errors[path].pop(0), "", None, None)
        if path.startswith("/compare/"):
            return {"behind_by": self.behind, "base_commit": {"sha": "latest"}}
        if path.startswith("/issues/"):
            return {"labels": [{"name": name} for name in self.labels]}
        return self.pull if method == "GET" else None

    def merge(self, result="success"):
        return merge_pull_request.merge(self.api, "o/r", 7, "s", result)

    def sent(self):
        return [c.args for c in self.api.call.call_args_list if c.args[0] != "GET"]

    def test_merges_checked_commit(self):
        self.assertEqual(self.merge(), (True, None))
        self.assertEqual(self.sent()[0], ("PUT", "/pulls/7/merge", {"sha": "s", "merge_method": "merge"}))
        self.assertEqual(self.sent()[1][:2], ("DELETE", "/git/refs/heads/claude/issue-5"))
        self.assertEqual(self.sent()[2], ("PATCH", "/issues/5", {"state": "closed", "state_reason": "completed"}))

    def test_cleanup_failure_is_not_merge_failure(self):
        self.errors = {"/git/refs/heads/claude/issue-5": [422]}
        self.assertEqual(self.merge(), (True, None))
        self.assertEqual(self.sent()[2][0], "PATCH")

    def refused(self, result="success"):
        merged, reason = self.merge(result)
        self.assertFalse(merged)
        self.assertEqual(self.sent(), [])
        return reason

    def test_failed_ci(self):
        self.assertIn("CI", self.refused("failure"))

    def test_label_is_removed(self):
        self.labels = ["bug"]
        self.assertIn("外された", self.refused())

    def test_branch_is_changed(self):
        self.pull["head"]["sha"] = "other"
        self.assertIn("ブランチが変わった", self.refused())

    def test_other_branch(self):
        self.pull["head"]["ref"] = "feature"
        self.assertIn("対象のプルリクエストではない", self.refused())

    def test_old_base_restarts_ci(self):
        self.behind = 1
        self.assertEqual(self.merge(), (False, None))
        self.assertEqual(self.sent()[0], ("POST", "/merges", {"base": "claude/issue-5", "head": "latest"}))
        self.assertEqual(self.sent()[1][2], {"ref": "claude/issue-5", "inputs": {"base": "latest", "merge": "7"}})

    def test_conflict(self):
        self.behind, self.errors = 1, {"/merges": [409]}
        self.assertIn("409", self.merge()[1])

    def test_waits_for_required_check(self):
        self.errors = {"/pulls/7/merge": [405, 405]}
        self.assertEqual(self.merge(), (True, None))
        self.errors = {"/pulls/7/merge": [405] * 10}
        self.assertIn("405", self.merge()[1])


if __name__ == "__main__":
    unittest.main()
