# SPDX-License-Identifier: MIT
"""Compile and link C and C++ clients using an existing MinGW Clang driver."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from abi import ConsumerProfile
from compiler import ROOT, invoke, symbols
from config import targets


def check(output, target, driver):
    spec = targets()[target]
    profile = ConsumerProfile(spec)
    kit = output / "h5-libs" / target
    record = json.loads((kit / "libraries.json").read_text())
    profile.check(record)
    flags = ["-D_FILE_OFFSET_BITS=64"]
    if spec["bits"] == 32:
        flags.append("-D_USE_32BIT_TIME_T")
    if profile.lconv_size == 152:
        flags.append("-DLR_P3_LCONV")
    prefix = "_" if spec["bits"] == 32 else ""
    status = ["_stat", "_wstat", "_fstat"]
    if spec["bits"] == 64:
        status = [name + "64i32" for name in status]
    imported = spec["bits"] == 32 or profile.lconv_size == 152
    expected = {("__imp_" if imported else "") + prefix + n for n in status}
    expected.update(prefix + n for n in ("getwc", "putwc", "fgetwc", "fputwc"))
    # The GNU headers redirect the unsuffixed names by time width.
    # time32 has two different i64 spellings. Both time64 SDKs call
    # the 64i32 entry points directly and import the full 64-bit ones.
    search_imports = {"_findclose"}
    for op in ("first", "next"):
        if spec["bits"] == 32:
            search_imports.update(("_find" + op, "_wfind" + op,
                                   "_find" + op + "32i64", "_wfind" + op + "i64"))
        else:
            for stem in ("_find", "_wfind"):
                expected.add(stem + op + "64i32")
                search_imports.add(stem + op + "64")
    expected.update("__imp_" + prefix + n for n in search_imports)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "kit"
        shutil.copytree(kit, work)
        invoke(work, "clang", "--target=" + profile.target, "-c", ROOT / "src/frame.S",
               "-o", "frame.obj")
        for lang in ("c", "c++"):
            subprocess.run([driver, "-x", lang, *flags, "-Iinclude", "-c",
                            ROOT / "tests/mingw_client.c", "-o", "consumer.obj"],
                           cwd=work, check=True)
            profile.check_objects(invoke, work, ["consumer.obj"])
            actual = symbols(work, "--undefined-only", ["consumer.obj"])
            if actual != expected:
                raise ValueError((target, lang, "unexpected references", sorted(expected ^ actual)))
            invoke(work, "lld-link", "/dll", "/noentry", "/nodefaultlib", "/opt:noref",
                   "/out:client.dll", "/map:client.map", "consumer.obj", "frame.obj", "@link.rsp")
            rows = [line.split() for line in (work / "client.map").read_text().splitlines()]
            for name in sorted(expected):
                owners = [row[-1] for row in rows if len(row) >= 4 and row[1] == name]
                if len(owners) != 1 or not owners[0].startswith("longreach-"):
                    raise ValueError((target, lang, "unexpected provider", name, owners))
                print(target, lang, name, owners[0])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--target", choices=targets(), required=True)
    parser.add_argument("--driver", required=True, help="Absolute path to target Clang wrapper")
    args = parser.parse_args()
    check(args.output.resolve(), args.target, args.driver)
