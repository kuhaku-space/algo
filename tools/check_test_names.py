#!/usr/bin/env python3
"""Check that every verify test is named and placed after its problem.

The rules are summarized in docs/testing.md.  Whether a Library Checker
problem belongs to the category its directory names is not checked here: that
needs categories.toml from the network.  Keep the category list below in step
with categories.toml.
"""

from __future__ import annotations

import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUFFIX = ".test.cpp"

PROBLEM_PATTERN = re.compile(r"^// competitive-verifier: PROBLEM (\S+)$", re.MULTILINE)
YOSUPO_URL = re.compile(r"^https://judge\.yosupo\.jp/problem/([a-z0-9_]+)$")
AOJ_URL = re.compile(r"^https://onlinejudge\.u-aizu\.ac\.jp/problems/([A-Za-z0-9_]+)$")
YUKICODER_URL = re.compile(r"^https://yukicoder\.me/problems/no/([1-9][0-9]*)$")
# Course problems such as ALDS1_1_C or CGL_7_G; the rest are volume problems.
AOJ_COURSE_ID = re.compile(r"^[A-Z]+[0-9]*_[0-9]+_[A-Z]$")
LABEL = re.compile(r"^[a-z0-9_]+$")

# Category names of library-checker-problems' categories.toml, in snake_case.
YOSUPO_CATEGORIES = frozenset(
    {
        "big_integer",
        "convolution",
        "data_structure",
        "enumerative_combinatorics",
        "geometry",
        "graph",
        "linear_algebra",
        "number_theory",
        "other",
        "polynomial",
        "sample",
        "set_power_series",
        "string",
        "tree",
    }
)


def expected_location(url: str) -> tuple[str, str] | str:
    """Return ``(directory pattern, problem id)`` for ``url``, or an error message."""
    if m := YOSUPO_URL.match(url):
        return "yosupo/<category>", m.group(1)
    if m := AOJ_URL.match(url):
        problem = m.group(1)
        return ("aoj/course" if AOJ_COURSE_ID.match(problem) else "aoj/challenge"), problem
    if m := YUKICODER_URL.match(url):
        return "yukicoder", m.group(1)
    return f"問題 URL を解釈できない: {url}"


def check_file(path: str, source: str) -> tuple[list[str], tuple[str, bool] | None]:
    """Check one test; return its errors and ``(problem key, is the bare name)``."""
    match = PROBLEM_PATTERN.search(source)
    if match is None:
        return [f"{path}: `// competitive-verifier: PROBLEM <URL>` の行がない"], None
    location = expected_location(match.group(1))
    if isinstance(location, str):
        return [f"{path}: {location}"], None
    directory, problem = location

    errors: list[str] = []
    parent, _, name = path.rpartition("/")
    parent = parent.removeprefix("test/")
    if directory == "yosupo/<category>":
        category = parent.removeprefix("yosupo/")
        if not parent.startswith("yosupo/") or category not in YOSUPO_CATEGORIES:
            errors.append(f"{path}: Library Checker の分類のディレクトリに置く")
    elif parent != directory:
        errors.append(f"{path}: test/{directory}/ に置く")

    stem = name.removesuffix(SUFFIX)
    base, dot, label = stem.partition(".")
    if base != problem or (dot and not LABEL.match(label)):
        errors.append(
            f"{path}: ファイル名は {problem}{SUFFIX} か {problem}.<ライブラリ名>{SUFFIX} にする"
        )
    return errors, (f"{parent}/{problem}", not dot)


def check(files: dict[str, str]) -> list[str]:
    """Check every ``path -> source`` pair, including the bare name per problem."""
    errors: list[str] = []
    bare: defaultdict[str, list[str]] = defaultdict(list)
    for path in sorted(files):
        file_errors, key = check_file(path, files[path])
        errors += file_errors
        if key is None:
            continue
        problem, is_bare = key
        paths = bare[problem]  # register the problem even when every test is labelled
        if is_bare:
            paths.append(path)
    for problem, paths in sorted(bare.items()):
        if len(paths) != 1:
            errors.append(
                f"{problem}: ラベルなしの test がちょうど 1 本必要（{len(paths)} 本ある）"
            )
    return errors


def main() -> int:
    files = {
        path.relative_to(ROOT).as_posix(): path.read_text(encoding="utf-8")
        for path in (ROOT / "test").rglob(f"*{SUFFIX}")
    }
    errors = check(files)
    for error in errors:
        print(error, file=sys.stderr)
    if errors:
        return 1
    print(f"test の名前と置き場所: {len(files)} 本を確認した")
    return 0


if __name__ == "__main__":
    sys.exit(main())
