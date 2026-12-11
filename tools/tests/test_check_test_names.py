from __future__ import annotations

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_test_names import check


def source(url: str) -> str:
    return f"// competitive-verifier: PROBLEM {url}\n#include <iostream>\n"


YOSUPO = source("https://judge.yosupo.jp/problem/shortest_path")


class CheckTest(unittest.TestCase):
    def test_accepts_each_judge(self) -> None:
        files = {
            "test/yosupo/graph/shortest_path.test.cpp": YOSUPO,
            "test/yosupo/graph/shortest_path.traced.test.cpp": YOSUPO,
            "test/aoj/course/CGL_1_C.test.cpp": source(
                "https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_C"
            ),
            "test/aoj/course/ALDS1_14_B.test.cpp": source(
                "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_14_B"
            ),
            "test/aoj/challenge/0558.test.cpp": source(
                "https://onlinejudge.u-aizu.ac.jp/problems/0558"
            ),
            "test/yukicoder/263.test.cpp": source("https://yukicoder.me/problems/no/263"),
        }
        self.assertEqual(check(files), [])

    def test_rejects_name_other_than_problem_id(self) -> None:
        errors = check({"test/yosupo/graph/dijkstra.test.cpp": YOSUPO})
        self.assertEqual(len(errors), 1)
        self.assertIn("shortest_path.test.cpp", errors[0])

    def test_rejects_unknown_yosupo_category(self) -> None:
        errors = check({"test/yosupo/math/shortest_path.test.cpp": YOSUPO})
        self.assertEqual(len(errors), 1)
        self.assertIn("分類", errors[0])

    def test_rejects_wrong_aoj_directory(self) -> None:
        course = source("https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_C")
        volume = source("https://onlinejudge.u-aizu.ac.jp/problems/0558")
        errors = check(
            {
                "test/aoj/cgl/CGL_1_C.test.cpp": course,
                "test/aoj/joi/0558.test.cpp": volume,
            }
        )
        self.assertEqual(len(errors), 2)
        self.assertIn("test/aoj/course/", errors[0])
        self.assertIn("test/aoj/challenge/", errors[1])

    def test_rejects_zero_padded_yukicoder_url(self) -> None:
        errors = check(
            {"test/yukicoder/0263.test.cpp": source("https://yukicoder.me/problems/no/0263")}
        )
        self.assertEqual(len(errors), 1)
        self.assertIn("解釈できない", errors[0])

    def test_rejects_bad_label(self) -> None:
        errors = check(
            {
                "test/yosupo/graph/shortest_path.test.cpp": YOSUPO,
                "test/yosupo/graph/shortest_path.2-nd.test.cpp": YOSUPO,
            }
        )
        self.assertEqual(len(errors), 1)
        self.assertIn("<ライブラリ名>", errors[0])

    def test_requires_exactly_one_bare_name(self) -> None:
        only_labelled = check({"test/yosupo/graph/shortest_path.traced.test.cpp": YOSUPO})
        self.assertEqual(len(only_labelled), 1)
        self.assertIn("0 本", only_labelled[0])

    def test_rejects_missing_problem_line(self) -> None:
        errors = check({"test/yukicoder/263.test.cpp": "#include <iostream>\n"})
        self.assertEqual(len(errors), 1)
        self.assertIn("PROBLEM", errors[0])


if __name__ == "__main__":
    unittest.main()
