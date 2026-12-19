"""文書の相対リンクと、ADR のメタデータ・一覧の整合を調べる。"""
import re
import sys

from common import REPO_DIR, relative, setup_output

ADR_DIR = REPO_DIR / "document" / "adr"


def check_links():
    errors = []
    for path in [*sorted((REPO_DIR / "document").rglob("*.md")), REPO_DIR / "CLAUDE.md"]:
        text = re.sub(r"```.*?```", "", path.read_text(encoding="utf-8"), flags=re.DOTALL)
        for link in re.findall(r"\]\(([^)#\s]+)(?:#[^)]*)?\)", text):
            if "://" not in link and not (path.parent / link).exists():
                errors.append("%s: リンク切れ：%s" % (relative(path), link))
    return errors


def check_adr():
    errors = []
    readme = (ADR_DIR / "README.md").read_text(encoding="utf-8")
    known_tags = set(re.findall(r"`([a-z-]+)`", readme.split("### タグ")[1].split("## 決まり")[0]))
    listed = {m[0]: m[1:] for m in re.findall(
        r"^\| \[(\d{4})\]\(([^)]+)\) \| (.*?) \| (\S+) \| (.*?) \| (\S+) \|$", readme, re.MULTILINE)}
    files = sorted(ADR_DIR.glob("[0-9]*.md"))
    for number, path in enumerate(files, 1):
        rel = relative(path)
        header = re.match(r"---\n(.*?)\n---\n", path.read_text(encoding="utf-8"), re.DOTALL)
        if not header:
            errors.append("%s: メタデータがない" % rel)
            continue
        meta = dict(re.findall(r"^(\w+): (.*)$", header.group(1), re.MULTILINE))
        tags = re.findall(r"[a-z-]+", meta.get("tags", ""))
        if meta.get("id") != '"%s"' % path.name[:4] or path.name[:4] != "%04d" % number:
            errors.append("%s: 番号がファイル名か連番と合わない" % rel)
        for tag in set(tags) - known_tags:
            errors.append("%s: README.md の表にないタグ：%s" % (rel, tag))
        if meta.get("status") == "superseded" and "superseded_by" not in meta:
            errors.append("%s: superseded_by がない" % rel)
        expected = (path.name, meta.get("title"), meta.get("category"), ", ".join(tags), meta.get("status"))
        if listed.get(path.name[:4]) != expected:
            errors.append("%s: README.md の一覧と合わない" % rel)
    return errors


def main():
    setup_output()
    errors = check_links() + check_adr()
    for error in errors:
        print(error)
    print("文書の問題：%d件" % len(errors) if errors else "文書の問題なし")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
