from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from syntax_check import affected_tests


class AffectedTestsTest(unittest.TestCase):
    def setUp(self) -> None:
        self.dir = tempfile.TemporaryDirectory()
        self.root = Path(self.dir.name)
        self.lib = self.root / "lib"

    def tearDown(self) -> None:
        self.dir.cleanup()

    def write(self, relative: str, text: str) -> Path:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def test_follows_includes_through_headers(self) -> None:
        base = self.write("lib/a/base.hpp", "#pragma once\n")
        self.write("lib/a/user.hpp", '#pragma once\n#include "a/base.hpp"\n')
        direct = self.write("test/direct.test.cpp", '#include "a/base.hpp"\n')
        indirect = self.write("test/indirect.test.cpp", '#include "a/user.hpp"\n')
        other = self.write("test/other.test.cpp", "#include <vector>\n")
        tests = [direct, indirect, other]
        self.assertEqual(affected_tests([base], self.lib, tests), [direct, indirect])

    def test_ignores_includes_in_comments(self) -> None:
        base = self.write("lib/a/base.hpp", '/// #include "a/base.hpp"\n')
        test = self.write("test/doc.test.cpp", '/// #include "a/base.hpp"\n')
        self.assertEqual(affected_tests([base], self.lib, [test]), [])

    def test_selects_changed_tests_and_survives_cycles(self) -> None:
        self.write("lib/a/x.hpp", '#include "a/y.hpp"\n')
        self.write("lib/a/y.hpp", '#include "a/x.hpp"\n')
        test = self.write("test/cycle.test.cpp", '#include "a/x.hpp"\n')
        self.assertEqual(affected_tests([test], self.lib, [test]), [test])
        self.assertEqual(affected_tests([], self.lib, [test]), [])


if __name__ == "__main__":
    unittest.main()
