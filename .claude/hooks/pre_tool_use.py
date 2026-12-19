"""Claude Code の PreToolUse フック。判定は engine/ci/guard.py に任せ、ここでは入出力の形式だけを変換する。"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "engine" / "ci"))


def decide(tool, tool_input):
    """(判断, 理由) を返す。止める必要がなければ None。"""
    import guard
    if tool in ("Bash", "PowerShell"):
        command = tool_input.get("command", "")
        reason = guard.deny_command(command)
        if reason:
            return "deny", reason
        reason = guard.confirm_command(command)
        return ("ask", reason) if reason else None

    paths = [tool_input.get(key) for key in ("file_path", "notebook_path", "path", "glob", "pattern")]
    if tool == "Grep":
        paths = [tool_input.get("path"), tool_input.get("glob")]
    judge = guard.deny_access if tool in ("Read", "Grep", "Glob") else guard.deny_write
    if judge is guard.deny_write:
        paths = paths[:2]
    for path in filter(None, paths):
        reason = judge(path)
        if reason:
            return "deny", reason
    return None


def main():
    try:
        data = json.loads(sys.stdin.buffer.read().decode("utf-8"))
        decision = decide(data.get("tool_name", ""), data.get("tool_input") or {})
    except Exception as error:
        # 判定できないときは、通さずに止める
        sys.stderr.buffer.write(("フックの判定に失敗した：%r" % error).encode("utf-8"))
        return 2
    if decision:
        print(json.dumps({"hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": decision[0],
            "permissionDecisionReason": decision[1],
        }}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
