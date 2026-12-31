# SPDX-License-Identifier: MIT
"""Distribute only reference-verified kit files and named integration documents."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile

from compiler import ROOT, digest
from config import targets
from verify import verify


def archive(path, files):
    # Fixed timestamps, metadata and ordering. STORE avoids zlib version drift.
    with zipfile.ZipFile(path, "x") as package:
        for name, content in sorted(files.items()):
            entry = zipfile.ZipInfo(name)
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            package.writestr(entry, content)
    with zipfile.ZipFile(path) as check:
        if check.namelist() != sorted(files) or any(
                check.read(key) != value for key, value in files.items()):
            raise ValueError(("archive readback", path))


def bundle(output, dest, revision):
    if not re.fullmatch("[0-9a-f]{40}", revision):
        raise ValueError("use the full source commit SHA")
    verify(output, optional=True)
    reference = json.loads((ROOT / "tests/reference.json").read_text())["targets"]
    dest.mkdir(parents=True)
    sums = []
    for profile in targets():
        expected = reference[profile]
        kit = output / "h5-libs" / profile
        extra = output / "wcsnlen" / profile
        files = {}
        for folder, prefix, name, key in (
            (kit, "", "libraries.json", "manifest_sha256"),
            (extra, "wcsnlen/", "wcsnlen.json", "wcsnlen_manifest_sha256"),
        ):
            manifest = (folder / name).read_bytes()
            if hashlib.sha256(manifest).hexdigest() != expected[key]:
                raise ValueError(("unexpected manifest", profile, name))
            files[prefix + name] = manifest
            for rel, sha in json.loads(manifest)["sha256"].items():
                content = (folder / rel).read_bytes()
                if hashlib.sha256(content).hexdigest() != sha:
                    raise ValueError(("unexpected kit file", profile, rel))
                files[prefix + rel] = content
        for doc in ("docs/integration.md", "docs/verification.md",
                    "docs/reproduction.md", "docs/review_resolution.md"):
            files[doc] = (ROOT / doc).read_bytes()
        files["SOURCE.txt"] = (
            "https://github.com/OpenKaryon/longreach-crt/tree/" + revision + "\n"
            "Profile " + profile + "\n"
            "Use docs/integration.md and link.rsp from this directory.\n"
            "The wcsnlen archive is optional and requires a single provider.\n"
        ).encode()
        files["SHA256SUMS"] = "".join(
            hashlib.sha256(content).hexdigest() + "  " + name + "\n"
            for name, content in sorted(files.items())).encode()
        path = dest / ("longreach-crt-" + profile + "-" + revision[:12] + ".zip")
        archive(path, files)
        sums.append(digest(path) + "  " + path.name + "\n")
    (dest / "SHA256SUMS").write_bytes("".join(sums).encode())
    print("".join(sums), end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True, help="already built kit tree")
    parser.add_argument("--dest", type=Path, required=True, help="new directory for ZIP files")
    parser.add_argument("--revision", required=True, help="full source commit SHA")
    args = parser.parse_args()
    bundle(args.output, args.dest, args.revision)
