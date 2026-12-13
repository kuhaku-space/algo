#!/usr/bin/env python3
"""Syntax-check the verify tests a change affects, printing only what failed.

    python3 tools/syntax_check.py [PATH...]

PATH is a header under lib/ or a test under test/.  A header selects every test
that includes it, directly or through other headers.  Without PATH, the headers
and tests changed since the merge base with origin/main (committed or not) are
used.  Most verify failures are compile errors, so this reproduces them faster
than fetching CI logs.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from collections.abc import Iterable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "lib"
TEST = ROOT / "test"
SUFFIX = ".test.cpp"
COMMAND = ["g++", "-std=c++23", "-I", "lib", "-Wall", "-Wextra", "-fsyntax-only"]
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.MULTILINE)
# Lines of compiler output shown per test; the first error is what matters.
MAX_LINES = 20


def includes(path: Path, lib: Path) -> list[Path]:
    """Files included with quotes, resolved like ``-I lib`` (or beside ``path``)."""
    found = []
    for name in INCLUDE.findall(path.read_text(encoding="utf-8", errors="replace")):
        for candidate in (path.parent / name, lib / name):
            if candidate.is_file():
                found.append(candidate.resolve())
                break
    return found


def affected_tests(targets: Iterable[Path], lib: Path, tests: Iterable[Path]) -> list[Path]:
    """Tests among ``tests`` that are in ``targets`` or include one of them."""
    wanted = {path.resolve() for path in targets}
    reaches: dict[Path, bool] = {}

    def reaches_target(path: Path) -> bool:
        if path not in reaches:
            reaches[path] = False  # breaks include cycles
            reaches[path] = path in wanted or any(
                reaches_target(child) for child in includes(path, lib)
            )
        return reaches[path]

    return sorted(test for test in tests if reaches_target(test.resolve()))


def changed_files() -> list[Path]:
    """Headers and tests changed since the merge base with origin/main."""

    def git(*args: str) -> list[str]:
        result = subprocess.run(
            ["git", *args], cwd=ROOT, check=True, capture_output=True, text=True
        )
        return result.stdout.split()

    base = git("merge-base", "HEAD", "origin/main")[0]
    names = git("diff", "--name-only", base) + git("ls-files", "--others", "--exclude-standard")
    return [
        ROOT / name
        for name in names
        if (name.startswith("lib/") and name.endswith(".hpp"))
        or (name.startswith("test/") and name.endswith(SUFFIX))
        if (ROOT / name).is_file()
    ]


def compile_test(test: Path) -> tuple[Path, int, str]:
    result = subprocess.run(
        [*COMMAND, test.relative_to(ROOT)], cwd=ROOT, capture_output=True, text=True
    )
    return test, result.returncode, result.stderr


def main(argv: list[str]) -> int:
    targets = [Path(arg).resolve() for arg in argv] if argv else changed_files()
    tests = affected_tests(targets, LIB, TEST.rglob(f"*{SUFFIX}"))
    if not tests:
        print("確認する test がない")
        return 0
    failed = 0
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for test, status, stderr in pool.map(compile_test, tests):
            if not stderr:
                continue
            failed += status != 0
            lines = stderr.splitlines()
            label = "失敗" if status else "警告"
            print(f"== {label}: {test.relative_to(ROOT)}")
            print("\n".join(lines[:MAX_LINES]))
            if len(lines) > MAX_LINES:
                print(f"（ほか {len(lines) - MAX_LINES} 行）")
    print(f"構文チェック: {len(tests)} 本中 {failed} 本が失敗")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
