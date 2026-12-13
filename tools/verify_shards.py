#!/usr/bin/env python3
"""Plan the verify matrix: launch only the shards that have something to verify.

competitive-verifier splits only the files that need verifying, so in most runs
most shards verify nothing.  This asks it how many files each shard would verify
and writes ``matrix=<json>`` to ``$GITHUB_OUTPUT``, a strategy matrix holding the
busy shards plus shard 00, which always runs.  Each entry carries ``work``,
whether that shard verifies anything (and so needs its problem cache).

A shard that is not launched verifies nothing in this run, so the answer must
match what each shard's Verify step decides.  It does: both read the same
verify_files.json and previous result (artifacts), the same commit's git
timestamps, and the test data hashes, which exist only for Library Checker
(hash.json in its repository, cloned here) and LOCALCASE.  So the plan does
not depend on the problem cache.  They can disagree only if Library Checker
changes between this job and the shards; then a test whose upstream data
changed may go unverified until the next run, never a change of ours.

Shard 00 always runs: each shard's result.json carries a copy of the whole
previous result (``newest: false``), so idle shards' results are contained in
shard 00's, and shard 00 alone emits the constant verifications (``IGNORE``).

If the per-shard counts do not add up to the files needing verification, or
anything here fails, the split is assumed to have changed: warn and launch
every shard.
"""

from __future__ import annotations

import argparse
import json
import logging
import math
import os
import sys
from collections.abc import Callable, Sequence
from pathlib import Path
from typing import Any


def count_per_shard(*, verify_files: Path, prev_result: Path | None, split_size: int) -> list[int]:
    """Files each shard verifies, as ``competitive-verifier verify`` decides it.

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
        split_state=SplitState(size=split_size, index=0),
    )
    # Pulls the Library Checker repository, whose hash.json decides whether
    # its test data changed; Verify does the same first.
    verifier.sync_testdata()

    counts: list[int] = []
    for index in range(split_size):
        # current_verification_files is a cached_property of the split; the
        # files needing verification are computed once and reused.
        verifier.split_state = SplitState(size=split_size, index=index)
        verifier.__dict__.pop("current_verification_files", None)
        counts.append(len(verifier.current_verification_files))

    remaining = len(verifier.remaining_verification_files)
    if sum(counts) != remaining:
        raise RuntimeError(f"shards cover {sum(counts)} files, but {remaining} need verifying")
    return counts


def plan(counts: Sequence[int] | None, split_size: int) -> dict[str, Any]:
    """The strategy matrix; ``None`` counts launch every shard, as before."""
    include = [
        {"index": f"{index:02d}", "work": counts is None or counts[index] > 0}
        for index in range(split_size)
        if index == 0 or counts is None or counts[index] > 0
    ]
    return {"include": include}


def try_count(count: Callable[[], list[int]]) -> list[int] | None:
    try:
        return count()
    except Exception as error:
        print(f"::warning::could not tell which shards have work: {error!r}")
        return None


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify-files", type=Path, required=True)
    parser.add_argument("--prev-result", type=Path)
    parser.add_argument("--split-size", type=int, required=True)
    args = parser.parse_args(argv)
    if not 1 <= args.split_size <= 100:
        parser.error("--split-size must be between 1 and 100")
    logging.basicConfig(level=logging.INFO)

    counts = try_count(
        lambda: count_per_shard(
            verify_files=args.verify_files,
            prev_result=args.prev_result,
            split_size=args.split_size,
        )
    )
    if counts is not None:
        print(f"files to verify per shard: {counts}")
    matrix = plan(counts, args.split_size)
    print(f"launching shards: {[entry['index'] for entry in matrix['include']]}")

    line = f"matrix={json.dumps(matrix, separators=(',', ':'))}\n"
    if output := os.getenv("GITHUB_OUTPUT"):
        with open(output, "a", encoding="utf-8") as file:
            file.write(line)
    else:
        sys.stdout.write(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
