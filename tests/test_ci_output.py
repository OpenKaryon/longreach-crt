# SPDX-License-Identifier: MIT
"""Check the CI parser using synthetic functional output only."""

from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from ci_windows import check_output


class WindowsOutput(unittest.TestCase):
    def test_allowed_reasons(self):
        for culture in ("Japanese LC_CTYPE", "Japanese LC_MONETARY", "UTF-8 locale", "UTF-8 LC_CTYPE"):
            with self.subTest(culture=culture):
                line = "SKIP native " + culture + " unavailable"
                self.assertEqual(check_output("native_locale", [line, "OK"], ["OK"]), 1)
        self.assertEqual(check_output("positive", ["OK"], ["OK"]), 0)

    def test_unexpected_or_duplicate(self):
        skip = "SKIP native UTF-8 locale unavailable"
        for stem, lines in (("native_locale", [skip, skip, "OK"]),
                            ("native_locale", ["SKIP unknown", "OK"]),
                            ("native_locale", [skip]),
                            ("positive", [skip, "OK"])):
            with self.subTest(stem=stem, lines=lines), self.assertRaises(ValueError):
                check_output(stem, lines, ["OK"])


if __name__ == "__main__":
    unittest.main()
