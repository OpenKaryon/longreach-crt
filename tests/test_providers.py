# SPDX-License-Identifier: MIT
"""Check both sides of the actual installed-kit call routes."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from providers import check_routes, routes


class Providers(unittest.TestCase):
    def test_import_slots_and_functions(self):
        for prefix, extended in (("_", False), ("", False), ("", True)):
            for stem, expected in routes(prefix, extended).items():
                checks = dict(expected)
                for name in ("fread", "fwrite"):
                    if prefix + name in checks:
                        checks["__imp_" + prefix + name] = checks[prefix + name]
                for name, member in (("wcrtomb_s", "wcrtomb.obj"), ("_iswctype_l", "ctype.obj")):
                    if "__imp_" + prefix + name in checks:
                        checks[prefix + name] = "longreach-consumer:" + member
                if extended and stem == "native_locale":
                    checks[prefix + "localeconv"] = "longreach-consumer:h5_lconv.obj"
                rows = [["0001:0", name, "0", provider] for name, provider in checks.items()]
                check_routes(rows, expected, prefix)
                for row in rows:
                    with self.subTest(prefix=prefix, extended=extended, name=row[1]):
                        original = row[-1]
                        row[-1] = "different:wrong.obj"
                        with self.assertRaises(ValueError):
                            check_routes(rows, expected, prefix)
                        row[-1] = original
                        with self.assertRaises(ValueError):
                            check_routes([r for r in rows if r is not row], expected, prefix)
                        with self.assertRaises(ValueError):
                            check_routes(rows + [row], expected, prefix)


if __name__ == "__main__":
    unittest.main()
