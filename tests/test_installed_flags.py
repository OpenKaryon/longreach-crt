# SPDX-License-Identifier: MIT
"""The installed-kit consumer must ignore the recorded build directory."""

from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from compiler import installed_cflags


class InstalledFlags(unittest.TestCase):
    def test_missing_include_root(self):
        with self.assertRaises(ValueError):
            installed_cflags({"cflags": ["-include", "longreach/lconv.h", "-c"]})

    def test_ambiguous_include_root(self):
        with self.assertRaises(ValueError):
            installed_cflags({"cflags": ["-I/first", "-I/second", "-c"]})

    def test_empty_or_split_include(self):
        for args in (["-I"], ["-I", "/old/include"], ["-I", "-c"]):
            with self.subTest(args=args), self.assertRaises(ValueError):
                installed_cflags({"cflags": args})

    def test_relocated_record_and_unchanged_input(self):
        record = {"cflags": ["--target=i686-w64-windows-gnu", "-I/first-tree/include",
                             "-include", "longreach/file_contract.h", "-c"]}
        before = list(record["cflags"])
        flags = installed_cflags(record)
        self.assertEqual(flags[1], "-Iinclude")
        self.assertEqual(record["cflags"], before)
        self.assertEqual(flags[2:], before[2:])


if __name__ == "__main__":
    unittest.main()
