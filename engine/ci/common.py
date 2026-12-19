"""engine/ci の各スクリプトで共有する処理。Python の標準ライブラリだけを使う。"""
import os
import re
import subprocess
import sys
from pathlib import Path

CI_DIR = Path(__file__).resolve().parent
ENGINE_DIR = CI_DIR.parent
REPO_DIR = ENGINE_DIR.parent
WORKSPACE_DIR = ENGINE_DIR / "_workspace"
DESIGN_DOC = REPO_DIR / "document" / "program" / "project_design.md"

CPP_SUFFIXES = {".cpp", ".hpp", ".h", ".inl"}
CONSOLE_FOLDERS = ("xbox", "ps5", "switch2")


def setup_output():
    """リダイレクト先でも日本語が文字化けしないようにする。"""
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="replace")


def relative(path):
    """リポジトリからの相対パス（/ 区切り）。リポジトリの外なら None。"""
    full = os.path.normcase(os.path.abspath(path))
    root = os.path.normcase(str(REPO_DIR))
    if full != root and not full.startswith(root + os.sep):
        return None
    return os.path.relpath(os.path.abspath(path), REPO_DIR).replace("\\", "/")


def is_console_path(path):
    """コンソール固有のフォルダ（private/<コンソール>/）の中か。"""
    pattern = r"(^|[\\/])private[\\/]+(%s)([\\/]|$)" % "|".join(CONSOLE_FOLDERS)
    return re.search(pattern, str(path), re.IGNORECASE) is not None


def git(*args):
    result = subprocess.run(
        ["git", "-c", "core.quotepath=false", *args],
        cwd=REPO_DIR, capture_output=True, encoding="utf-8", errors="replace")
    if result.returncode != 0:
        raise RuntimeError("git %s: %s" % (" ".join(args), result.stderr.strip()))
    return result.stdout


def is_own_cpp(rel):
    """自分たちが書く C++ のファイルか（外部ライブラリ・生成物・コンソール固有を除く）。"""
    return (rel.startswith(("engine/libs/", "engine/tests/"))
            and os.path.splitext(rel)[1].lower() in CPP_SUFFIXES
            and not is_console_path(rel))
