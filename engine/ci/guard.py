"""AIの操作を止める条件。どのAIツールのフックからも呼べるように、ツール固有の形式を持ち込まない。"""
import re

from common import CONSOLE_FOLDERS, is_console_path, relative

PROTECTED = {
    "engine/thirdparty/": "外部ライブラリは直接編集しない",
    "engine/tools/bin/": "ビルド済みのツールは直接編集しない",
    "engine/_workspace/": "ビルド成果物と生成コードは直接編集しない。生成元を直す",
}

CONSOLE_REASON = ("コンソール固有のコードは外部のAIサービスに送れないため、読み書きできない（ADR 0004）。"
                  "人が作業する")

# 履歴や作業中の変更が失われる git の操作
DESTRUCTIVE_GIT = [
    (r"push\b[^|;&]*\s(--force\S*|-[a-z]*f[a-z]*|\+\S+)", "強制プッシュ"),
    (r"reset\b[^|;&]*\s--(hard|merge|keep)\b", "変更の破棄"),
    (r"clean\b[^|;&]*\s(-[a-z]*f|--force)", "未追跡のファイルの削除"),
    (r"checkout\b[^|;&]*\s(--\s|\.(\s|$)|-f\b|--force)", "変更の破棄"),
    (r"restore\b(?![^|;&]*--staged)", "変更の破棄"),
    (r"restore\b[^|;&]*--worktree", "変更の破棄"),
    (r"stash\s+(drop|clear)\b", "退避した変更の削除"),
    (r"branch\b[^|;&]*\s(-D\b|--delete\s+--force)", "ブランチの強制削除"),
    (r"commit\b[^|;&]*\s--amend\b", "履歴の書き換え"),
    (r"(rebase|filter-branch|filter-repo)\b", "履歴の書き換え"),
]


def deny_access(path):
    """読み書きのどちらも禁止する理由。問題なければ None。"""
    return CONSOLE_REASON if is_console_path(path) else None


def deny_write(path):
    """書き込みを禁止する理由。問題なければ None。"""
    rel = relative(path)
    if rel is not None:
        for prefix, reason in PROTECTED.items():
            if (rel.lower() + "/").startswith(prefix):
                return "%s は編集禁止：%s" % (prefix, reason)
    return deny_access(path)


def deny_command(command):
    """コマンドの実行を禁止する理由。問題なければ None。

    コンソールのフォルダ名を含むコマンドだけを検出する。親フォルダを再帰的に読むコマンドは検出できない。
    """
    pattern = r"private[\\/]+(%s)\b" % "|".join(CONSOLE_FOLDERS)
    return CONSOLE_REASON if re.search(pattern, command, re.IGNORECASE) else None


def confirm_command(command):
    """人の確認が必要な理由。不要なら None。"""
    for match in re.finditer(r"\bgit(\.exe)?\b(\s+(-C|-c)\s+(\"[^\"]*\"|'[^']*'|\S+))*\s+(?P<rest>[^\n]*)", command):
        for pattern, reason in DESTRUCTIVE_GIT:
            if re.match(pattern, match.group("rest")):
                return "破壊的な git の操作（%s）" % reason
    return None
