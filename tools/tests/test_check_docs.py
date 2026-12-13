from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import check_docs
from check_docs import check, code_blocks

ENTRY = "| Task | Read |\n| --- | --- |\n| Write code | `docs/style.md` |\n"


class CheckDocsTest(unittest.TestCase):
    def setUp(self) -> None:
        self.dir = tempfile.TemporaryDirectory()
        self.root = Path(self.dir.name)
        self.write("AGENTS.md", ENTRY)
        self.write("docs/style.md", "# 規約\n\n- 書く。\n")
        (self.root / "docs" / "generated" / "graph").mkdir(parents=True)

    def tearDown(self) -> None:
        self.dir.cleanup()

    def write(self, relative: str, text: str) -> None:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def test_accepts_a_clean_tree(self) -> None:
        self.assertEqual(check(self.root), [])

    def test_rejects_subdirectories_and_other_files(self) -> None:
        self.write("docs/notes/survey.md", "# 調査\n")
        self.write("docs/config.toml", "a = 1\n")
        errors = check(self.root)
        self.assertEqual(len(errors), 2)
        self.assertTrue(all("直下の .md" in error for error in errors))

    def test_requires_every_doc_in_the_entry_table(self) -> None:
        self.write("docs/extra.md", "# 追加\n")
        self.assertEqual(check(self.root), ["docs/extra.md: AGENTS.md の表に載せる"])

    def test_reports_missing_references(self) -> None:
        self.write("docs/style.md", "- `docs/gone.md` を見る。\n")
        self.assertEqual(check(self.root), ["docs/style.md: docs/gone.md が無い"])

    def test_limits_size(self) -> None:
        self.write("docs/style.md", "あ" * (check_docs.MAX_DOC_CHARS + 1))
        errors = check(self.root)
        self.assertEqual(len(errors), 1)
        self.assertIn(f"{check_docs.MAX_DOC_CHARS + 1} 文字", errors[0])

    def test_rejects_dates(self) -> None:
        self.write("docs/style.md", "- 2026-09-07 に移行した。\n- v1.2-3 は版。\n")
        self.assertEqual(
            check(self.root), ["docs/style.md:1: 日付 2026-09-07。現在の規則だけを書く"]
        )

    def test_rejects_duplicate_code_blocks(self) -> None:
        block = "```sh\nmise run lint\n```\n"
        self.write("AGENTS.md", ENTRY + block)
        self.write("docs/style.md", "- 走らせる:\n\n  ```sh\n  mise run lint\n  ```\n")
        errors = check(self.root)
        self.assertEqual(len(errors), 1)
        self.assertIn("AGENTS.md:4, docs/style.md:3", errors[0])

    def test_code_blocks_ignore_indentation_and_blank_lines(self) -> None:
        text = "```cpp\n  int a;\n\n  int b;\n```\n"
        self.assertEqual(code_blocks(text), [(1, "int a;\nint b;")])

    def test_repository_docs_pass(self) -> None:
        self.assertEqual(check(check_docs.ROOT), [])


if __name__ == "__main__":
    unittest.main()
