"""engine/ci のスクリプト自身のテスト。"""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import check_rules
import ci
import guard
from common import REPO_DIR

TABLE = check_rules.load_dependency_table("""
| 数学 | `math` | 計算 | なし |
| コア | `core` | 仕組み | `math` |
| モジュール | `image` | 画像 | `core` |
| グラフィックス | `rhi` | 抽象化 | `core` |
| グラフィックス | `render_core` | 描画 | `rhi` |
| ゲームエンジン | `engine_game` | アクタ | `render_core` |
""")


def rules(path, text, private_files=None):
    return [v.rule for v in check_rules.check_source(path, text, TABLE, private_files or {})]


class RulesTest(unittest.TestCase):
    def test_exception(self):
        path = "engine/libs/core/private/a/A.cpp"
        self.assertEqual(rules(path, "void F() { throw 1; }"), ["no-exception"])
        self.assertEqual(rules(path, "// throw\nauto s = \"try\"; /* catch */ bool TryGet();"), [])

    def test_line_number_survives_comments(self):
        found = check_rules.check_source(
            "engine/libs/core/private/a/A.cpp", "/* a\n b */\nthrow 1;", TABLE, {})
        self.assertEqual(found[0].line, 3)

    def test_dependency(self):
        path = "engine/libs/engine/engine_game/private/a/A.cpp"
        self.assertEqual(rules(path, '#include "rhi/Device.hpp"'), ["dependency"])
        self.assertEqual(rules(path, '#include "render_core/A.hpp"\n#include "core/A.hpp"\n#include "math/A.hpp"'), [])
        self.assertEqual(rules(path, '// #include "rhi/Device.hpp"'), [])
        self.assertEqual(rules("engine/libs/math/private/A.cpp", '#include "core/A.hpp"'), ["dependency"])

    def test_public_header(self):
        path = "engine/libs/graphics/rhi/public/rhi/A.hpp"
        self.assertEqual(rules(path, "#pragma once\n#include <d3d12.h>"), ["hidden-header"])
        self.assertEqual(rules(path, "#include <vector>"), ["pragma-once"])
        self.assertEqual(rules("engine/libs/graphics/rhi/private/a/A.cpp", "#include <d3d12.h>"), [])
        self.assertEqual(rules("engine/libs/core/public/core/window/win/W.hpp", "#pragma once"), ["platform-in-public"])

    def test_private_include(self):
        path = "engine/libs/graphics/rhi/private/a/A.cpp"
        owners = {"task/Queue.hpp": {"core"}, "a/B.hpp": {"rhi"}}
        self.assertEqual(rules(path, '#include "task/Queue.hpp"\n#include "a/B.hpp"', owners), ["private-include"])

    def test_table(self):
        self.assertEqual(check_rules.check_table(TABLE), [])
        cyclic = {"rhi": (3, {"render"}), "render": (3, {"rhi"})}
        self.assertIn("循環依存", check_rules.check_table(cyclic)[0].message)
        upward = {"core": (1, {"rhi"}), "rhi": (3, set())}
        self.assertIn("下位層から上位層", check_rules.check_table(upward)[0].message)
        skipping = {"app": (5, {"rhi"}), "rhi": (3, set())}
        self.assertIn("飛び越し", check_rules.check_table(skipping)[0].message)

    def test_baseline(self):
        v = check_rules.Violation("no-exception", "a.cpp", 1, "")
        self.assertEqual(check_rules.new_violations([v], {"no-exception|a.cpp": 1}), [])
        self.assertEqual(len(check_rules.new_violations([v, v], {"no-exception|a.cpp": 1})), 2)


class GuardTest(unittest.TestCase):
    def test_write(self):
        for path in ("engine/thirdparty/glm/a.h", "engine/_workspace/a", "engine/tools/bin/a.exe",
                     "engine/libs/../_workspace/a", "ENGINE/ThirdParty/a",
                     "engine/libs/core/private/ps5/A.cpp"):
            self.assertIsNotNone(guard.deny_write(str(REPO_DIR / path)), path)
        for path in ("engine/libs/core/private/win/A.cpp", "engine/tools/build/a.cs", "document/a.md"):
            self.assertIsNone(guard.deny_write(str(REPO_DIR / path)), path)
        self.assertIsNone(guard.deny_write("C:/elsewhere/a.txt"))

    def test_console(self):
        self.assertIsNotNone(guard.deny_access(r"engine\libs\graphics\rhi\private\Switch2\A.cpp"))
        self.assertIsNone(guard.deny_access("engine/libs/core/private/win/A.cpp"))
        self.assertIsNotNone(guard.deny_command("cat engine/libs/core/private/xbox/A.cpp"))
        self.assertIsNone(guard.deny_command("cat engine/libs/core/private/win/A.cpp"))

    def test_destructive_git(self):
        for command in ("git push --force", "git push -f origin a", "git push origin +master",
                        "cd a && git reset --hard HEAD~1", "git clean -fd", "git checkout -- a.cpp",
                        "git checkout .", "git restore a.cpp", "git restore --staged --worktree a",
                        "git commit --amend", "git -C engine rebase master", "git branch -D a", "git stash drop"):
            self.assertIsNotNone(guard.confirm_command(command), command)
        for command in ("git push origin feature-f", "git reset a.cpp", "git checkout -b a", "git checkout master",
                        "git restore --staged a", "git commit -m 'reset --hard'", "git stash", "git log --oneline",
                        "git diff -- a.cpp"):
            self.assertIsNone(guard.confirm_command(command), command)


class TestEnvironmentTest(unittest.TestCase):
    def test_temp_folder_is_inside_run_folder(self):
        run_dir = ci.OUTPUT_DIR / "run" / "core_unit"
        env = ci.make_test_environment(run_dir, run_dir / "report.xml", "Tick*")
        self.assertEqual({env["TEMP"], env["TMP"]}, {str(run_dir / ".tmp")})
        self.assertEqual(env["GTEST_FILTER"], "Tick*")


class ErrorSummaryTest(unittest.TestCase):
    def test_summary(self):
        source = str(REPO_DIR / "engine" / "libs" / "a.cpp")
        log = "\n".join([
            "%s(3,5): error : unknown type name 'X' [C:\\a\\core.vcxproj]" % source,
            "  12>%s(3,5): error : unknown type name 'X' [C:\\a\\b.vcxproj]" % source,
            "%s(1,1): warning : something" % source,
            "b.lib(b.obj) : error LNK2019: unresolved external symbol F [C:\\a\\core.vcxproj]",
            "LINK : fatal error LNK1104: cannot open file 'a.lib' [C:\\a\\core.vcxproj]",
        ])
        self.assertEqual(ci.summarize_errors(log), [
            "engine/libs/a.cpp:3: error: unknown type name 'X'",
            "b.lib(b.obj): error LNK2019: unresolved external symbol F",
            "LINK: error LNK1104: cannot open file 'a.lib'",
        ])


if __name__ == "__main__":
    unittest.main()
