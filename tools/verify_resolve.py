#!/usr/bin/env python3
"""Run ``competitive-verifier oj-resolve`` over chunks of files in parallel.

oj-resolve resolves one file at a time, calling g++ for each, so on its own it
uses a single core.  Every file is resolved independently, so splitting the
tracked files into chunks and merging the outputs gives the same
verify_files.json (~32 s on one core for ~470 files before).  A file appearing
in two chunks fails the merge.  Only the public CLI is used; ``--include`` is a
``git ls-files`` pathspec, so file names with glob characters are rejected.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from collections.abc import Iterable, Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import Any

GLOB_CHARACTERS = frozenset("*?[")


def tracked_files() -> list[str]:
    stdout = subprocess.run(
        ["git", "ls-files", "-z"], check=True, capture_output=True, text=True
    ).stdout
    return sorted(filter(None, stdout.split("\0")))


def split_chunks(files: Sequence[str], count: int) -> list[list[str]]:
    """Deal files round-robin so that each chunk gets a mix of directories."""
    count = max(count, 1)
    chunks = [list(files[index::count]) for index in range(count)]
    return [chunk for chunk in chunks if chunk]


def resolve_command(
    chunk: Sequence[str], *, exclude: Sequence[str], config: str | None
) -> list[str]:
    command = ["competitive-verifier", "oj-resolve", "--include", *chunk]
    if exclude:
        command += ["--exclude", *exclude]
    if config:
        command += ["--config", config]
    return command


def merge(parts: Iterable[dict[str, Any]]) -> dict[str, Any]:
    """Union the ``files`` of each output; a file resolved twice is a bug."""
    files: dict[str, Any] = {}
    for part in parts:
        if set(part) - {"files"}:
            raise ValueError(f"unexpected keys in oj-resolve output: {sorted(part)}")
        part_files = part.get("files") or {}
        if duplicated := files.keys() & part_files.keys():
            raise ValueError(f"resolved more than once: {sorted(duplicated)}")
        files.update(part_files)
    return {"files": dict(sorted(files.items()))}


def run_chunk(command: list[str]) -> dict[str, Any]:
    # Logs go to stderr and are passed through; the JSON comes on stdout.
    stdout = subprocess.run(command, check=True, stdout=subprocess.PIPE, text=True).stdout
    return json.loads(stdout)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--exclude", nargs="*", default=[])
    parser.add_argument("--config")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    args = parser.parse_args(argv)

    files = tracked_files()
    # Paths are passed to `git ls-files` as pathspecs, where these are globs.
    if globbing := [path for path in files if GLOB_CHARACTERS & set(path)]:
        print(f"error: file names with glob characters: {globbing}", file=sys.stderr)
        return 1

    commands = [
        resolve_command(chunk, exclude=args.exclude, config=args.config)
        for chunk in split_chunks(files, args.jobs)
    ]
    with ThreadPoolExecutor(max_workers=len(commands)) as pool:
        parts = list(pool.map(run_chunk, commands))

    merged = merge(parts)
    args.output.write_text(json.dumps(merged, ensure_ascii=False), encoding="utf-8")
    print(f"resolved {len(merged['files'])} files in {len(commands)} chunks", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
