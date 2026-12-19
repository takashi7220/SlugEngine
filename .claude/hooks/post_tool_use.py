"""Claude Code の PostToolUse フック。編集した C++ を整形し、規則の違反があればその場で伝える。"""
import json
import os
import subprocess
import sys
from pathlib import Path

CI_DIR = Path(__file__).resolve().parents[2] / "engine" / "ci"
sys.path.insert(0, str(CI_DIR))


def main():
    from common import is_own_cpp, relative
    data = json.loads(sys.stdin.buffer.read().decode("utf-8"))
    path = (data.get("tool_input") or {}).get("file_path")
    rel = relative(path) if path else None
    if not rel or not is_own_cpp(rel):
        return 0
    messages = []
    for script in ("format_code.py", "check_rules.py"):
        result = subprocess.run([sys.executable, str(CI_DIR / script), path], capture_output=True,
                                env=dict(os.environ, PYTHONUTF8="1"))
        if result.returncode != 0:
            messages.append((result.stdout + result.stderr).decode("utf-8", "replace").strip())
    if messages:
        # 終了コード 2 の標準エラー出力は、Claude に伝わる
        sys.stderr.buffer.write("\n".join(messages).encode("utf-8"))
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
