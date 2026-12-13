from __future__ import annotations

import contextlib
import io
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import verify_shard_has_work
from verify_shard_has_work import decide, main


def failing() -> int:
    raise ModuleNotFoundError("No module named 'competitive_verifier'")


class DecideTest(unittest.TestCase):
    def decide_quietly(self, count) -> bool:
        with contextlib.redirect_stdout(io.StringIO()):
            return decide(count)

    def test_files_to_verify_mean_work(self) -> None:
        self.assertTrue(self.decide_quietly(lambda: 2))

    def test_no_files_mean_no_work(self) -> None:
        self.assertFalse(self.decide_quietly(lambda: 0))

    def test_failure_falls_back_to_work(self) -> None:
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertTrue(decide(failing))
        self.assertIn("::warning::", out.getvalue())


class MainTest(unittest.TestCase):
    def run_main(self, files: int) -> str:
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "output"
            with (
                mock.patch.dict(os.environ, {"GITHUB_OUTPUT": str(output)}),
                mock.patch.object(verify_shard_has_work, "count_shard_files", return_value=files),
                contextlib.redirect_stdout(io.StringIO()),
            ):
                main(["--verify-files", "v.json", "--split-size", "10", "--split-index", "3"])
            return output.read_text(encoding="utf-8")

    def test_writes_true(self) -> None:
        self.assertEqual(self.run_main(1), "has-work=true\n")

    def test_writes_false(self) -> None:
        self.assertEqual(self.run_main(0), "has-work=false\n")


if __name__ == "__main__":
    unittest.main()
