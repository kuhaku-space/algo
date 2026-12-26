from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from render_reference_site import (
    LIBRARY_ALL_AC,
    TEST_ACCEPTED,
    TEST_WAITING_JUDGE,
    TEST_WRONG_ANSWER,
    SiteCounts,
    build_site,
    embedded_code,
    library_icon,
    parse_front_matter,
    result_row,
    rewrite_links,
    test_icon,
    testcase_groups,
)


class StatusIconTest(unittest.TestCase):
    def test_test_statuses(self) -> None:
        self.assertEqual(test_icon(frozenset({"success"})), TEST_ACCEPTED)
        self.assertEqual(test_icon(frozenset({"failure"})), TEST_WRONG_ANSWER)
        self.assertEqual(test_icon(frozenset({"skipped"})), TEST_WAITING_JUDGE)

    def test_library_status(self) -> None:
        self.assertEqual(library_icon(frozenset({"success"})), LIBRARY_ALL_AC)


class TestcaseGroupsTest(unittest.TestCase):
    @staticmethod
    def verification(**overrides: object) -> dict[str, object]:
        return {
            "verification_name": "g++",
            "status": "failure",
            "last_execution_time": "2026-12-20T22:01:46.167507Z",
            "testcases": [
                {"name": "small_00", "status": "AC", "elapsed": 0.0067, "memory": 11.256},
                {"name": "max_00", "status": "TLE", "elapsed": 1.2345, "memory": None},
            ],
            **overrides,
        }

    def test_formats_each_case_and_marks_the_slowest(self) -> None:
        (group,) = testcase_groups({"verifications": [self.verification()]})
        self.assertIsNone(group["name"])
        self.assertEqual(group["executed"], "2026-12-21T07:01:46.167507+09:00")
        self.assertEqual(group["slowest"], "1,234 ms")
        self.assertEqual(group["total"], "1,241 ms")
        self.assertEqual(group["heaviest"], "11.3 MB")
        self.assertEqual(
            group["cases"],
            [
                {
                    "name": "small_00",
                    "status": "AC",
                    "elapsed": "7 ms",
                    "memory": "11.3 MB",
                    "slowest": False,
                },
                {
                    "name": "max_00",
                    "status": "TLE",
                    "elapsed": "1,234 ms",
                    "memory": "—",
                    "slowest": True,
                },
            ],
        )

    def test_names_groups_only_when_there_are_several(self) -> None:
        groups = testcase_groups(
            {"verifications": [self.verification(), self.verification(verification_name="clang")]}
        )
        self.assertEqual([group["name"] for group in groups], ["g++", "clang"])

    def test_omits_verifications_without_cases(self) -> None:
        self.assertEqual(testcase_groups(None), [])
        self.assertEqual(
            testcase_groups(
                {
                    "verifications": [
                        self.verification(testcases=None),
                        self.verification(testcases=[]),
                    ]
                }
            ),
            [],
        )


class ResultRowTest(unittest.TestCase):
    @staticmethod
    def row(result_file: object, icon: str = TEST_ACCEPTED) -> dict[str, Any]:
        path = "test/yosupo/graph/scc.test.cpp"
        return result_row(path, f"{path}.html", icon, "https://example.com/scc", result_file)

    def test_sums_up_every_verification_of_the_file(self) -> None:
        row = self.row(
            {
                "verifications": [
                    TestcaseGroupsTest.verification(),
                    TestcaseGroupsTest.verification(
                        last_execution_time="2026-12-21T22:01:46Z",
                        testcases=[{"name": "a", "status": "AC", "elapsed": 2.0, "memory": 20.0}],
                    ),
                ]
            },
            TEST_WRONG_ANSWER,
        )
        self.assertEqual(row["name"], "yosupo/graph/scc")
        self.assertEqual((row["cases"], row["failed"]), (3, 1))
        self.assertEqual(row["slowest"], {"value": 2.0, "text": "2,000 ms"})
        self.assertEqual(row["heaviest"], {"value": 20.0, "text": "20.0 MB"})
        self.assertEqual(row["executed"], "2026-12-22T07:01:46+09:00")

    def test_leaves_unmeasured_columns_empty(self) -> None:
        skipped = {"verifications": [TestcaseGroupsTest.verification(testcases=None)]}
        for result_file in (None, skipped):
            with self.subTest(result_file=result_file):
                row = self.row(result_file, TEST_WAITING_JUDGE)
                for column in ("cases", "slowest", "total", "heaviest", "executed"):
                    self.assertIsNone(row[column])
                self.assertEqual(row["failed"], 0)

    def test_failures_sort_before_the_rest(self) -> None:
        icons = [TEST_ACCEPTED, TEST_WAITING_JUDGE, TEST_WRONG_ANSWER]
        rows = sorted((self.row(None, icon) for icon in icons), key=lambda row: row["order"])
        self.assertEqual([row["icon"] for row in rows], icons[::-1])


class MarkdownTest(unittest.TestCase):
    def test_front_matter_keeps_quoted_values(self) -> None:
        values, content = parse_front_matter('---\ntitle: "素集合"\n---\n\n本文\n')
        self.assertEqual(values["title"], "素集合")
        self.assertEqual(content, "本文\n")

    def test_markdown_links_become_html_links(self) -> None:
        self.assertEqual(
            rewrite_links("[a](union_find/union_find.md) [b](../x.md#member-y)"),
            "[a](union_find/union_find.html) [b](../x.html#member-y)",
        )

    def test_test_links_point_to_verification_pages(self) -> None:
        self.assertEqual(
            rewrite_links("[t](../../../test/aoj/1.x.test.cpp) — [問題](https://a.jp/test/b.cpp)"),
            "[t](../../test/aoj/1.x.test.cpp.html) — [問題](https://a.jp/test/b.cpp)",
        )

    def test_code_spans_are_left_alone(self) -> None:
        self.assertEqual(rewrite_links("`operator[](int)`"), "`operator[](int)`")


class EmbeddedCodeTest(unittest.TestCase):
    def test_omits_optional_bundle_errors(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "sample.hpp").write_text("raw source\n", encoding="utf-8")
            (root / "bundled.hpp").write_text("bundled source\n", encoding="utf-8")
            (root / "bundle-error.txt").write_text("traceback\n", encoding="utf-8")

            result = embedded_code(
                root,
                "sample.hpp",
                {
                    "additonal_sources": [
                        {"name": "bundled", "path": "bundled.hpp"},
                        {"name": "bundle error", "path": "bundle-error.txt"},
                    ]
                },
            )

            self.assertEqual(
                result,
                [
                    {"name": "default", "code": "raw source\n"},
                    {"name": "bundled", "code": "bundled source\n"},
                ],
            )


class BuildSiteTest(unittest.TestCase):
    def build(self, root: Path) -> SiteCounts:
        (root / "lib" / "ds").mkdir(parents=True)
        (root / "test").mkdir()
        (root / "docs" / "generated" / "ds" / "sample").mkdir(parents=True)
        (root / "site-config" / "static" / "_layouts").mkdir(parents=True)
        (root / "lib" / "ds" / "sample.hpp").write_text(
            "#pragma once\nint sample();\n", encoding="utf-8"
        )
        (root / "test" / "sample.test.cpp").write_text(
            '#include "ds/sample.hpp"\nint main() {}\n', encoding="utf-8"
        )
        (root / "docs" / "generated" / "ds" / "sample.md").write_text(
            "---\n"
            'title: "見本"\n'
            'reference_kind: "header"\n'
            'reference_category: "ds"\n'
            'reference_slug: "ds/sample"\n'
            'reference_source: "lib/ds/sample.hpp"\n'
            'reference_include: "ds/sample.hpp"\n'
            "---\n\n"
            "# 見本\n\n[`sample`](sample/sample.md)\n",
            encoding="utf-8",
        )
        (root / "docs" / "generated" / "ds" / "sample" / "sample.md").write_text(
            "---\n"
            'title: "sample"\n'
            'reference_kind: "function"\n'
            'reference_category: "ds"\n'
            'reference_slug: "ds/sample"\n'
            'reference_source: "lib/ds/sample.hpp"\n'
            'reference_include: "ds/sample.hpp"\n'
            "---\n\n"
            "# sample\n",
            encoding="utf-8",
        )
        (root / "docs" / "generated" / "reference.json").write_text(
            json.dumps(
                {
                    "categories": [
                        {
                            "name": "ds",
                            "headers": [
                                {
                                    "name": "sample",
                                    "include": "ds/sample.hpp",
                                    "title": "見本",
                                    "url": "ds/sample.html",
                                    "entities": [
                                        {
                                            "name": "sample",
                                            "kind": "function",
                                            "url": "ds/sample/sample.html",
                                        }
                                    ],
                                }
                            ],
                        }
                    ],
                    "entries": [
                        {
                            "name": "sample",
                            "kind": "function",
                            "header": "ds/sample.hpp",
                            "title": "見本",
                            "url": "ds/sample/sample.html",
                        }
                    ],
                }
            ),
            encoding="utf-8",
        )
        (root / "site-config" / "_config.yml").write_text("title: Test\n", encoding="utf-8")
        (root / "site-config" / "index.md").write_text("Index\n", encoding="utf-8")

        verify_files = root / "verify_files.json"
        verify_files.write_text(
            json.dumps(
                {
                    "files": {
                        "lib/ds/sample.hpp": {
                            "dependencies": ["lib/ds/sample.hpp"],
                            "verification": [],
                            "document_attributes": {"links": []},
                        },
                        "test/sample.test.cpp": {
                            "dependencies": ["lib/ds/sample.hpp", "test/sample.test.cpp"],
                            "verification": [
                                {
                                    "name": "g++",
                                    "type": "problem",
                                    "problem": "https://example.com/problem",
                                }
                            ],
                            "document_attributes": {"links": []},
                        },
                    }
                }
            ),
            encoding="utf-8",
        )
        verify_result = root / "merged-result.json"
        verify_result.write_text(
            json.dumps(
                {
                    "files": {
                        "test/sample.test.cpp": {
                            "verifications": [
                                {
                                    "verification_name": "g++",
                                    "status": "success",
                                    "testcases": [
                                        {
                                            "name": "random_00",
                                            "status": "AC",
                                            "elapsed": 0.012,
                                            "memory": 4.0,
                                        }
                                    ],
                                }
                            ]
                        }
                    }
                }
            ),
            encoding="utf-8",
        )
        return build_site(
            root=root,
            docs_dir=root / "site-config",
            generated_dir=root / "docs" / "generated",
            destination=root / "_jekyll",
            verify_files_path=verify_files,
            verify_result_path=verify_result,
        )

    def test_builds_pages_from_verification_json(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            counts = self.build(root)

            self.assertEqual(counts, (1, 1, 1))
            header_page = (root / "_jekyll" / "reference" / "ds" / "sample.md").read_text(
                encoding="utf-8"
            )
            self.assertIn('"icon":"LIBRARY_ALL_AC"', header_page)
            self.assertIn('"type":"検証プログラム"', header_page)
            self.assertIn("[`sample`](sample/sample.html)", header_page)

            entity_page = (
                root / "_jekyll" / "reference" / "ds" / "sample" / "sample.md"
            ).read_text(encoding="utf-8")
            self.assertIn('"pageUrl":"ds/sample/sample.html"', entity_page)
            self.assertNotIn("relations", entity_page)

            navigation = json.loads(
                (root / "_jekyll" / "_data" / "reference.json").read_text(encoding="utf-8")
            )
            self.assertEqual(
                navigation["categories"][0]["headers"][0]["icon"], LIBRARY_ALL_AC
            )

            test_page = (root / "_jekyll" / "test" / "sample.test.cpp.md").read_text(
                encoding="utf-8"
            )
            self.assertIn('"url":"reference/ds/sample.html"', test_page)
            self.assertIn('"elapsed":"12 ms"', test_page)

            results_page = (root / "_jekyll" / "results.md").read_text(encoding="utf-8")
            self.assertIn('layout: "results"', results_page)
            self.assertIn('"count":1,"icon":"TEST_ACCEPTED"', results_page)
            self.assertIn('"url":"test/sample.test.cpp.html"', results_page)
            self.assertIn('"problem":"https://example.com/problem"', results_page)

    def test_offline_mode_needs_no_verification_data(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.build(root)
            counts = build_site(
                root=root,
                docs_dir=root / "site-config",
                generated_dir=root / "docs" / "generated",
                destination=root / "_offline",
                verify_files_path=None,
                verify_result_path=None,
            )
            self.assertEqual(counts, (1, 1, 1))


if __name__ == "__main__":
    unittest.main()
