#!/usr/bin/env python3
"""Tell whether a verify shard has anything to verify, before its problem cache is restored.

Restoring a shard's problem cache takes up to ~20 s, yet in most runs most
shards verify nothing.  This asks competitive-verifier which files the shard
would verify and writes ``has-work=true|false`` to ``$GITHUB_OUTPUT``.

The answer does not depend on the problem cache, so it is the one the Verify
step reaches: why that holds, and why a failure here answers ``true``, is
documented in docs/current/verify-workflow.md.
"""

from __future__ import annotations

import argparse
import logging
import math
import os
import sys
from collections.abc import Callable, Sequence
from pathlib import Path


def count_shard_files(
    *, verify_files: Path, prev_result: Path | None, split_size: int, split_index: int
) -> int:
    """Number of files the shard verifies, as ``competitive-verifier verify`` decides it.

    Mirrors ``competitive_verifier.verify.main.Verify._run`` of the pinned version.
    """
    # Installed only on the runner, by competitive-verifier/actions/setup.
    from competitive_verifier import github  # ty: ignore[import-not-found]
    from competitive_verifier.models import (  # ty: ignore[import-not-found]
        VerificationInput,
        VerifyCommandResult,
    )
    from competitive_verifier.verify.verifier import (  # ty: ignore[import-not-found]
        SplitState,
        Verifier,
    )

    verifications = VerificationInput.parse_file_relative(verify_files)
    previous = VerifyCommandResult.parse_file_relative(prev_result) if prev_result else None
    verifier = Verifier(
        verifications,
        use_git_timestamp=github.env.is_in_github_actions(),
        timeout=math.inf,
        default_tle=None,
        default_mle=None,
        prev_result=previous,
        download=True,
        split_state=SplitState(size=split_size, index=split_index),
    )
    # Pulls the Library Checker repository, whose hash.json decides whether
    # its test data changed; Verify does the same first.
    verifier.sync_testdata()
    return len(verifier.current_verification_files)


def decide(count: Callable[[], int]) -> bool:
    """Whether to restore the cache; any failure answers yes, the old behaviour."""
    try:
        files = count()
    except Exception as error:
        print(f"::warning::could not tell whether this shard has work: {error!r}")
        return True
    print(f"files to verify in this shard: {files}")
    return files > 0


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify-files", type=Path, required=True)
    parser.add_argument("--prev-result", type=Path)
    parser.add_argument("--split-size", type=int, required=True)
    parser.add_argument("--split-index", type=int, required=True)
    args = parser.parse_args(argv)
    logging.basicConfig(level=logging.INFO)

    has_work = decide(
        lambda: count_shard_files(
            verify_files=args.verify_files,
            prev_result=args.prev_result,
            split_size=args.split_size,
            split_index=args.split_index,
        )
    )
    line = f"has-work={'true' if has_work else 'false'}\n"
    if output := os.getenv("GITHUB_OUTPUT"):
        with open(output, "a", encoding="utf-8") as file:
            file.write(line)
    else:
        sys.stdout.write(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
