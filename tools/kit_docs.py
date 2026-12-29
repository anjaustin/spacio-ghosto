"""Keep local links in the source kit; label checkout-only references.

The journal is an archive: other documents quote the SHA-256 of parts of its
files. List their checkout-only links in USAGE.md so the journal stays
byte-for-byte intact. Elsewhere label those references in place.
"""
import posixpath
import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

LINK = re.compile(r"\[([^\]\n]+)\]\(([^)\n]+)\)")
INDEX = "\n## Journal links to the full checkout\n\n"


def target_of(doc, url):
    parts = urlsplit(url)
    if parts.scheme or parts.netloc or not parts.path:
        return None
    return posixpath.normpath(posixpath.join(posixpath.dirname(doc), unquote(parts.path)))


def journal_index(files, previous):
    rows = []
    for doc in sorted(files):
        if not doc.startswith("journal/") or not doc.endswith(".md"):
            continue
        targets = {target_of(doc, url) for _, url in LINK.findall(Path(doc).read_text())}
        for target in sorted(targets - files - {None}):
            row = f"* `{doc}` → `{target}`"
            # Repacking an extracted kit: its existing index vouches for
            # the checkout paths absent from the smaller tree.
            if not Path(target).exists() and row not in previous:
                raise ValueError(f"{doc}: missing link target {target}")
            rows.append(row)
    return INDEX + "\n".join(rows) + "\n" if rows else ""


def render(doc, files):
    """The kit's text of one document. Journal documents are returned as they are."""
    text = Path(doc).read_text()
    if doc.startswith("journal/"):
        return text

    def reference(match):
        label, url = match.groups()
        target = target_of(doc, url)
        if target is None or target in files:
            return match[0]
        if not Path(target).exists():
            raise ValueError(f"{doc}: missing link target {target}")
        fragment = urlsplit(url).fragment
        return f"{label} (full checkout: `{target}{fragment and '#' + fragment}`)"

    if doc == "USAGE.md":
        text, _, previous = text.partition(INDEX)
        text += journal_index(files, set(previous.splitlines()))
    return LINK.sub(reference, text)


if __name__ == "__main__":
    dest = Path(sys.argv[1])
    files = set(sys.argv[2:])
    for doc in sorted(files):
        if doc.endswith(".md") and not doc.startswith("journal/"):
            (dest / doc).write_text(render(doc, files))
