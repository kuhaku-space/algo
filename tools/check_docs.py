#!/usr/bin/env python3
"""Keep the agent-facing docs (AGENTS.md and docs/) small and in their places.

These docs are read only by agents, and every character is paid for in tokens,
so the checks are about cost:

- size: each file and the total stay under a budget (characters, not bytes,
  so Japanese is not counted three times).  Over budget, cut or move the
  text into code comments, docstrings or messages of checks;
- layout: docs/ holds only Markdown files directly under it (docs/generated/
  aside), and AGENTS.md names each of them, so nothing is unreachable;
- history: no dates, since docs state current rules only;
- duplicates: no code block appears twice, since a copy is read twice and
  drifts apart.
"""

from __future__ import annotations

import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENTRY = "AGENTS.md"
DOCS = "docs"
IGNORED = frozenset({"generated"})
MAX_ENTRY_CHARS = 3000
MAX_DOC_CHARS = 3000
MAX_TOTAL_CHARS = 12000

DOC_REFERENCE = re.compile(r"\bdocs/[\w./-]+\.md\b")
DATE = re.compile(r"(?<![\w.-])\d{4}-\d{2}(?:-\d{2})?(?![\w.-])")
FENCE = re.compile(r"^\s*(```|~~~)")


def code_blocks(text: str) -> list[tuple[int, str]]:
    """``(line, content)`` of each fenced block, ignoring indentation and blank lines."""
    blocks: list[tuple[int, str]] = []
    start, lines = 0, None
    for number, line in enumerate(text.splitlines(), 1):
        if FENCE.match(line):
            if lines is None:
                start, lines = number, []
            else:
                blocks.append((start, "\n".join(lines)))
                lines = None
        elif lines is not None and line.strip():
            lines.append(line.strip())
    return blocks


def check(root: Path) -> list[str]:
    errors: list[str] = []
    docs_dir = root / DOCS
    docs = sorted(docs_dir.glob("*.md"))
    for path in sorted(docs_dir.iterdir()):
        if path.name not in IGNORED and (path.is_dir() or path.suffix != ".md"):
            errors.append(f"{path.relative_to(root)}: docs/ には直下の .md だけを置く")

    entry = root / ENTRY
    files = [entry, *docs]
    texts = {path.relative_to(root).as_posix(): path.read_text(encoding="utf-8") for path in files}

    advice = "削るか、コードのコメントへ移す"
    total = sum(len(text) for text in texts.values())
    for name, text in texts.items():
        limit = MAX_ENTRY_CHARS if name == ENTRY else MAX_DOC_CHARS
        if len(text) > limit:
            errors.append(f"{name}: {len(text)} 文字（上限 {limit}）。{advice}")
    if total > MAX_TOTAL_CHARS:
        errors.append(f"合計 {total} 文字（上限 {MAX_TOTAL_CHARS}）。{advice}")

    listed = set(DOC_REFERENCE.findall(texts[ENTRY]))
    for path in docs:
        name = path.relative_to(root).as_posix()
        if name not in listed:
            errors.append(f"{name}: {ENTRY} の表に載せる")
    for name, text in texts.items():
        for reference in sorted(set(DOC_REFERENCE.findall(text))):
            if not (root / reference).is_file():
                errors.append(f"{name}: {reference} が無い")

    blocks: dict[str, list[str]] = defaultdict(list)
    for name, text in texts.items():
        for number, line in enumerate(text.splitlines(), 1):
            if found := DATE.search(line):
                errors.append(f"{name}:{number}: 日付 {found.group(0)}。現在の規則だけを書く")
        for number, block in code_blocks(text):
            if block:
                blocks[block].append(f"{name}:{number}")
    for places in blocks.values():
        if len(places) > 1:
            errors.append(f"{', '.join(places)}: 同じコードブロックがある。1 か所にまとめる")
    return errors


def main() -> int:
    errors = check(ROOT)
    for error in errors:
        print(error, file=sys.stderr)
    if errors:
        return 1
    print("ドキュメント: 問題なし")
    return 0


if __name__ == "__main__":
    sys.exit(main())
