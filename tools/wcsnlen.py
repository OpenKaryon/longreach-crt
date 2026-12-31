# SPDX-License-Identifier: MIT
"""Build the optional single-provider wide length archive without old toolchains."""

import argparse
import json
from pathlib import Path
import shutil
import tempfile

from abi import ConsumerProfile
from compiler import BIN, ROOT, cflags, digest, implementation_flags, invoke, symbols
from config import targets
from codeview import compiler_name, enabled, release_object
from inspect_coff import check_members

ARCHIVE = "longreach-h5-wcsnlen.lib"
MEMBER = "h5_wcsnlen.obj"


def build(output, name, spec):
    flags = cflags(spec, "gnu") + ConsumerProfile(spec).flags
    implementation = implementation_flags(flags) + ["-fdata-sections"]
    package = output / "wcsnlen" / name
    package.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        invoke(work, "clang", *implementation, ROOT / "src/h5_wcsnlen.cpp", "-o", MEMBER)
        if enabled():
            compiler_name(invoke(ROOT, "clang", "--version").splitlines()[0])
            release_object(work / MEMBER)
        ConsumerProfile(spec).check_objects(invoke, work, [MEMBER])
        prefix = "_" if spec["bits"] == 32 else ""
        expected = {prefix + "wcsnlen", "__imp_" + prefix + "wcsnlen"}
        if symbols(work, "--defined-only", [MEMBER]) != expected or symbols(work, "--undefined-only", [MEMBER]):
            raise ValueError((name, "unexpected wide length dependencies"))
        invoke(work, "llvm-ar", "rcsD", ARCHIVE, MEMBER)
        check_members(BIN, work, ARCHIVE, [MEMBER])
        if invoke(work, "llvm-ar", "t", ARCHIVE).splitlines() != [MEMBER]:
            raise ValueError((name, "unexpected wide length archive members"))
        shutil.copyfile(work / ARCHIVE, package / ARCHIVE)
    shutil.copyfile(ROOT / "LICENSE", package / "LICENSE")
    record = dict(target=spec["gnu"], file_abi=ConsumerProfile(spec).tag,
                  lconv_size=ConsumerProfile(spec).lconv_size, cflags=flags,
                  implementation_flags=implementation, definitions=sorted(expected), external=[],
                  sha256={p: digest(package / p) for p in (ARCHIVE, "LICENSE")})
    (package / "wcsnlen.json").write_text(json.dumps(record, sort_keys=True, indent=2) + "\n")
    print(name, "wcsnlen", digest(package / ARCHIVE), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--target", action="append", choices=sorted(targets()))
    args = parser.parse_args()
    for name in dict.fromkeys(args.target or list(targets())):
        build(args.output.resolve(), name, targets()[name])


if __name__ == "__main__":
    main()
