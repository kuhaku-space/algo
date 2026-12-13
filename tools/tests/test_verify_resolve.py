from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from verify_resolve import merge, resolve_command, split_chunks


class SplitChunksTest(unittest.TestCase):
    def test_deals_round_robin(self) -> None:
        self.assertEqual(
            split_chunks(["a", "b", "c", "d", "e"], 2), [["a", "c", "e"], ["b", "d"]]
        )

    def test_drops_empty_chunks(self) -> None:
        self.assertEqual(split_chunks(["a", "b"], 4), [["a"], ["b"]])

    def test_keeps_every_file_once(self) -> None:
        files = [f"f{i}" for i in range(23)]
        chunks = split_chunks(files, 4)
        self.assertEqual(sorted(file for chunk in chunks for file in chunk), sorted(files))

    def test_non_positive_count_is_one_chunk(self) -> None:
        self.assertEqual(split_chunks(["a", "b"], 0), [["a", "b"]])


class ResolveCommandTest(unittest.TestCase):
    def test_passes_options(self) -> None:
        self.assertEqual(
            resolve_command(["a.cpp"], exclude=["tools/"], config="c.toml"),
            [
                "competitive-verifier",
                "oj-resolve",
                "--include",
                "a.cpp",
                "--exclude",
                "tools/",
                "--config",
                "c.toml",
            ],
        )

    def test_omits_empty_options(self) -> None:
        self.assertEqual(
            resolve_command(["a.cpp"], exclude=[], config=None),
            ["competitive-verifier", "oj-resolve", "--include", "a.cpp"],
        )


class MergeTest(unittest.TestCase):
    def test_unions_and_sorts(self) -> None:
        merged = merge([{"files": {"b": 2}}, {"files": {"a": 1}}, {"files": {}}])
        self.assertEqual(list(merged["files"].items()), [("a", 1), ("b", 2)])

    def test_rejects_duplicates(self) -> None:
        with self.assertRaises(ValueError):
            merge([{"files": {"a": 1}}, {"files": {"a": 1}}])

    def test_rejects_unknown_keys(self) -> None:
        with self.assertRaises(ValueError):
            merge([{"files": {}, "other": 1}])


if __name__ == "__main__":
    unittest.main()
