from __future__ import annotations

import contextlib
import io
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import verify_shards
from verify_shards import main, plan, try_count


def indices(matrix: dict) -> list[tuple[str, bool]]:
    return [(entry["index"], entry["work"]) for entry in matrix["include"]]


class PlanTest(unittest.TestCase):
    def test_launches_busy_shards(self) -> None:
        self.assertEqual(
            indices(plan([2, 0, 1, 0], 4)), [("00", True), ("02", True)]
        )

    def test_always_launches_shard_00(self) -> None:
        self.assertEqual(indices(plan([0, 0, 3], 3)), [("00", False), ("02", True)])

    def test_idle_run_launches_only_shard_00(self) -> None:
        self.assertEqual(indices(plan([0] * 10, 10)), [("00", False)])

    def test_unknown_counts_launch_every_shard(self) -> None:
        self.assertEqual(
            indices(plan(None, 3)), [("00", True), ("01", True), ("02", True)]
        )

    def test_indices_are_two_digits(self) -> None:
        self.assertEqual(plan([0] * 11, 11)["include"][0]["index"], "00")
        self.assertEqual(plan([1] * 11, 11)["include"][10]["index"], "10")


class TryCountTest(unittest.TestCase):
    def test_failure_returns_none_with_warning(self) -> None:
        def failing() -> list[int]:
            raise ModuleNotFoundError("No module named 'competitive_verifier'")

        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertIsNone(try_count(failing))
        self.assertIn("::warning::", out.getvalue())

    def test_passes_counts_through(self) -> None:
        self.assertEqual(try_count(lambda: [1, 0]), [1, 0])


class MainTest(unittest.TestCase):
    def run_main(self, counts: list[int]) -> dict:
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "output"
            with (
                mock.patch.dict(os.environ, {"GITHUB_OUTPUT": str(output)}),
                mock.patch.object(verify_shards, "count_per_shard", return_value=counts),
                contextlib.redirect_stdout(io.StringIO()),
            ):
                main(["--verify-files", "v.json", "--split-size", str(len(counts))])
            key, value = output.read_text(encoding="utf-8").rstrip("\n").split("=", 1)
        self.assertEqual(key, "matrix")
        return json.loads(value)

    def test_writes_matrix(self) -> None:
        self.assertEqual(
            self.run_main([0, 1, 0]),
            {"include": [{"index": "00", "work": False}, {"index": "01", "work": True}]},
        )


if __name__ == "__main__":
    unittest.main()
