from __future__ import annotations

import json
import os
import stat
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import oj
from oj import (
    build_key,
    clean_bundled,
    is_built,
    load_token,
    optimize_option_to_flag,
    pch_is_current,
    pch_key,
    pch_matches,
    pragma_flags,
    problem_url,
    save_build_key,
    save_token,
    strip_preamble_pragmas,
    submit_page,
    yukicoder_submit_api,
)

TEMPLATE_LIKE = """\
#pragma GCC optimize("Ofast")
#pragma GCC optimize("fast-math,unroll-all-loops")
#include <bits/stdc++.h>
#pragma GCC optimize("O0")
int main() {}
"""


class CleanBundledTest(unittest.TestCase):
    def test_drops_line_markers_pragma_once_and_blank_lines(self) -> None:
        text = '#line 1 "a.cpp"\n#pragma once\n\nint x;\n\n\nint y;\n'
        self.assertEqual(clean_bundled(text), "int x;\nint y;\n")

    def test_drops_doc_comment_lines(self) -> None:
        text = "/// @file\n/// @brief A\nstruct A {\n    /// @brief f\n    void f();\n};\n"
        self.assertEqual(clean_bundled(text), "struct A {\n    void f();\n};\n")

    def test_cuts_trailing_doc_comment(self) -> None:
        text = "    int a;  ///< 説明\n    B,  ///< 説明\n"
        self.assertEqual(clean_bundled(text), "    int a;\n    B,\n")

    def test_keeps_other_comments(self) -> None:
        text = "// note\n//// rule\nint x;  // note\n"
        self.assertEqual(clean_bundled(text), text)


class OptimizeOptionToFlagTest(unittest.TestCase):
    def test_mapping(self) -> None:
        self.assertEqual(optimize_option_to_flag("O3"), "-O3")
        self.assertEqual(optimize_option_to_flag("Ofast"), "-Ofast")
        self.assertEqual(optimize_option_to_flag("unroll-loops"), "-funroll-loops")
        self.assertEqual(optimize_option_to_flag("-ffast-math"), "-ffast-math")


class PragmaFlagsTest(unittest.TestCase):
    def test_only_pragmas_before_stdcxx_include(self) -> None:
        self.assertEqual(
            pragma_flags(TEMPLATE_LIKE), ["-Ofast", "-ffast-math", "-funroll-all-loops"]
        )

    def test_separately_quoted_options(self) -> None:
        source = '#pragma GCC optimize("O3", "unroll-loops")\n#include <bits/stdc++.h>\n'
        self.assertEqual(pragma_flags(source), ["-O3", "-funroll-loops"])

    def test_without_include_reads_whole_source(self) -> None:
        self.assertEqual(pragma_flags('int a;\n#pragma GCC optimize("O2")\n'), ["-O2"])

    def test_no_pragmas(self) -> None:
        self.assertEqual(pragma_flags("#include <bits/stdc++.h>\n"), [])


class StripPreamblePragmasTest(unittest.TestCase):
    def test_blanks_only_preamble_pragmas_keeping_line_count(self) -> None:
        self.assertEqual(
            strip_preamble_pragmas(TEMPLATE_LIKE),
            '\n\n#include <bits/stdc++.h>\n#pragma GCC optimize("O0")\nint main() {}\n',
        )


class ProblemUrlTest(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.history = Path(tmp.name) / "download-history.jsonl"
        entries = [
            {"directory": "/ws", "url": "https://atcoder.jp/contests/abc1/tasks/abc1_a"},
            {"directory": "/other", "url": "https://yukicoder.me/problems/no/1"},
            {"directory": "/ws", "url": "https://atcoder.jp/contests/abc2/tasks/abc2_b"},
        ]
        lines = [json.dumps(e) for e in entries]
        self.history.write_text("\n".join([lines[0], "{broken", *lines[1:]]) + "\n")

    def test_problem_line_first(self) -> None:
        source = "// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/lca\n"
        url = problem_url(source, Path("/ws"), self.history)
        self.assertEqual(url, "https://judge.yosupo.jp/problem/lca")

    def test_latest_history_of_directory(self) -> None:
        source = "// competitive-verifier: PROBLEM\nint main() {}\n"
        url = problem_url(source, Path("/ws"), self.history)
        self.assertEqual(url, "https://atcoder.jp/contests/abc2/tasks/abc2_b")

    def test_none(self) -> None:
        self.assertIsNone(problem_url("", Path("/none"), self.history))
        self.assertIsNone(problem_url("", Path("/ws"), self.history.with_name("missing")))


class SubmitPageTest(unittest.TestCase):
    def test_atcoder(self) -> None:
        self.assertEqual(
            submit_page("https://atcoder.jp/contests/abc486/tasks/abc486_e?lang=ja"),
            "https://atcoder.jp/contests/abc486/submit?taskScreenName=abc486_e",
        )

    def test_yukicoder(self) -> None:
        self.assertEqual(
            submit_page("https://yukicoder.me/problems/no/1/"),
            "https://yukicoder.me/problems/no/1/submit",
        )
        self.assertEqual(
            submit_page("https://yukicoder.me/problems/123"),
            "https://yukicoder.me/problems/123/submit",
        )

    def test_others_unchanged(self) -> None:
        for url in [
            "https://judge.yosupo.jp/problem/lca",
            "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_1_A",
        ]:
            self.assertEqual(submit_page(url), url)


class YukicoderSubmitApiTest(unittest.TestCase):
    def test_paths(self) -> None:
        self.assertEqual(
            yukicoder_submit_api("https://yukicoder.me/problems/no/1"),
            "/api/v1/problems/no/1/submit",
        )
        self.assertEqual(
            yukicoder_submit_api("https://yukicoder.me/problems/123"),
            "/api/v1/problems/123/submit",
        )
        self.assertIsNone(yukicoder_submit_api("https://atcoder.jp/contests/a/tasks/a_a"))


class TokenTest(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / "dir" / "token.json"

    def test_round_trip_owner_only(self) -> None:
        save_token("ysb_x", 3600, self.path, now=1000)
        self.assertEqual(stat.S_IMODE(self.path.stat().st_mode), 0o600)
        self.assertEqual(load_token(self.path, now=2000), "ysb_x")

    def test_expired(self) -> None:
        save_token("ysb_x", 3600, self.path, now=1000)
        self.assertIsNone(load_token(self.path, now=4600))

    def test_no_expiry(self) -> None:
        save_token("ysb_x", None, self.path, now=1000)
        self.assertEqual(load_token(self.path, now=10**10), "ysb_x")

    def test_missing_or_broken(self) -> None:
        self.assertIsNone(load_token(self.path))
        self.path.parent.mkdir()
        self.path.write_text("{")
        self.assertIsNone(load_token(self.path))


class BuildKeyTest(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.out = Path(tmp.name) / "a.out"
        patcher = mock.patch.object(oj, "compiler_id", return_value="g++ 13.3.0")
        patcher.start()
        self.addCleanup(patcher.stop)

    def test_depends_on_compiler_command_and_source(self) -> None:
        key = build_key(["g++", "-O2", "-"], "int main() {}")
        self.assertEqual(key, build_key(["g++", "-O2", "-"], "int main() {}"))
        self.assertNotEqual(key, build_key(["g++", "-O1", "-"], "int main() {}"))
        self.assertNotEqual(key, build_key(["g++", "-O2", "-"], "int main() { }"))
        with mock.patch.object(oj, "compiler_id", return_value="g++ 15.1.0"):
            self.assertNotEqual(key, build_key(["g++", "-O2", "-"], "int main() {}"))

    def test_built_until_output_or_key_changes(self) -> None:
        self.assertFalse(is_built(self.out, "k"))
        self.out.write_bytes(b"binary")
        self.assertFalse(is_built(self.out, "k"))
        save_build_key(self.out, "k")
        self.assertTrue(is_built(self.out, "k"))
        self.assertFalse(is_built(self.out, "other"))
        st = self.out.stat()
        os.utime(self.out, ns=(st.st_atime_ns, st.st_mtime_ns + 1))
        self.assertFalse(is_built(self.out, "k"))

    def test_missing_output_or_broken_record(self) -> None:
        self.out.write_bytes(b"binary")
        save_build_key(self.out, "k")
        Path(f"{self.out}.hash").write_text("{")
        self.assertFalse(is_built(self.out, "k"))
        save_build_key(self.out, "k")
        self.out.unlink()
        self.assertFalse(is_built(self.out, "k"))


class PchKeyTest(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        gch = Path(tmp.name) / "stdc++.h.gch"
        gch.write_bytes(b"")
        self.key = Path(tmp.name) / "key.json"
        for target, value in [("PCH_GCH", gch), ("compiler_id", mock.Mock(return_value="g++ 13"))]:
            patcher = mock.patch.object(oj, target, value)
            patcher.start()
            self.addCleanup(patcher.stop)

    def test_matches_only_same_pragmas(self) -> None:
        self.key.write_text(json.dumps(pch_key(["-Ofast"])))
        self.assertTrue(pch_matches(["-Ofast"], self.key))
        self.assertFalse(pch_matches(["-O3"], self.key))
        self.assertTrue(pch_is_current(self.key))

    def test_stale_after_compiler_or_flags_change(self) -> None:
        self.key.write_text(json.dumps(pch_key(["-Ofast"])))
        with mock.patch.object(oj, "compiler_id", return_value="g++ 15"):
            self.assertFalse(pch_is_current(self.key))
        with mock.patch.object(oj, "RELEASE_FLAGS", ["-O3"]):
            self.assertFalse(pch_is_current(self.key))

    def test_missing_or_old_format(self) -> None:
        self.assertFalse(pch_is_current(self.key))
        self.key.write_text("-Ofast -ffast-math\n")  # the old flags file
        self.assertFalse(pch_is_current(self.key))
        self.assertFalse(pch_matches(["-Ofast", "-ffast-math"], self.key))
        self.key.write_text(json.dumps(pch_key([])))
        oj.PCH_GCH.unlink()
        self.assertFalse(pch_is_current(self.key))


if __name__ == "__main__":
    unittest.main()
