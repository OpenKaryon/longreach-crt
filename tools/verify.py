# SPDX-License-Identifier: MIT
"""Compare installed packages against the accepted file and library digests."""

import argparse
import json
from pathlib import Path

from compiler import ROOT, digest


def verify(output, optional=False):
    reference = json.loads((ROOT / "tests/reference.json").read_text())["targets"]
    total = libraries = 0
    for name, expected in reference.items():
        kit = output / "h5-libs" / name
        manifest = kit / "libraries.json"
        metadata = json.loads(manifest.read_text())
        if digest(manifest) != expected["manifest_sha256"]:
            raise ValueError((name, "manifest differs"))
        actual = {p.relative_to(kit).as_posix(): digest(p) for p in kit.rglob("*")
                  if p.is_file() and p != manifest}
        if actual != expected["files"] or actual != metadata["sha256"]:
            raise ValueError((name, "installed files differ"))
        if len(metadata["members"]) != expected["members"]:
            raise ValueError((name, "member count differs"))
        count = sum(path.endswith(".lib") for path in actual)
        if count != 6:
            raise ValueError((name, "archive count differs"))
        total += len(actual) + 1
        libraries += count
        if optional:
            package = output / "wcsnlen" / name
            optional_manifest = package / "wcsnlen.json"
            if digest(optional_manifest) != expected["wcsnlen_manifest_sha256"]:
                raise ValueError((name, "bounded wide length manifest differs"))
            data = json.loads(optional_manifest.read_text())
            path = package / "longreach-h5-wcsnlen.lib"
            if digest(path) != expected["wcsnlen_sha256"]:
                raise ValueError((name, "bounded wide length library differs"))
            if data["sha256"] != {p.name: digest(p) for p in package.iterdir()
                                  if p.name != "wcsnlen.json"}:
                raise ValueError((name, "bounded wide length package differs"))
            libraries += 1
        print(name, "21 files match including 6 libraries", flush=True)
    print(total, "accepted core files and", libraries, "libraries match", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--wcsnlen", action="store_true")
    args = parser.parse_args()
    verify(args.output.resolve(), args.wcsnlen)


if __name__ == "__main__":
    main()
