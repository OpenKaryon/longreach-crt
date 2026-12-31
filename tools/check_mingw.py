# SPDX-License-Identifier: MIT
"""Compile and link C and C++ clients using an existing MinGW Clang driver."""

import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from abi import ConsumerProfile
from compiler import ROOT, invoke, symbols
from config import targets


def check_sdk(work, driver, command, profile, prefix):
    """Check names supplied by the actual SDK in a separate driver link."""
    subprocess.run([*command, "-DLR_SDK_ROUTES", "-o", "external.obj"], cwd=work, check=True)
    profile.check_objects(invoke, work, ["external.obj"])
    p3 = profile.lconv_size == 152
    names = {"stat64"} if p3 else {"gmtime", "mktime", "localtime", "difftime"}
    actual = symbols(work, "--undefined-only", ["external.obj"])
    if actual != {prefix + n for n in names}:
        raise ValueError(("SDK references", sorted(actual)))
    (work / "main.c").write_text("int main(void) { return 0; }\n")
    subprocess.run([driver, "external.obj", "main.c", "-Wl,--no-gc-sections,-Map,sdk.map",
                    "-o", "sdk.exe"], cwd=work, check=True)
    if p3:
        rows = (work / "sdk.map").read_text()
        if not re.search(r"lib64_libmsvcrt_common_a-stat64\.o:\(\.text\)\s+\S+\s+\S+\s+\S+\s+stat64\b", rows):
            raise ValueError("missing MinGW stat64 wrapper")
    else:
        raw = invoke(work, "llvm-readobj", "--coff-imports", "sdk.exe")
        native = [block for block in raw.split("Import {") if "Name: msvcrt.dll" in block]
        if len(native) != 1 or not names <= set(re.findall(r"Symbol: (\w+)", native[0])):
            raise ValueError("missing native calendar providers")
    return names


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
    expected.update(prefix + n for n in ("fseek", "ftell", "fseeko64", "ftello64",
                                        "fgetpos", "fsetpos", "_configthreadlocale"))
    p3 = profile.lconv_size == 152
    expected.update(("__imp_" if p3 else "") + prefix + n for n in
                    ("_fseeki64", "_ftelli64", "_create_locale", "_free_locale", "_get_current_locale"))
    if p3:
        expected.update(("_fstat64", "_gmtime64", "_localtime64", "_mktime64", "_difftime64"))
    else:
        suffix = "i64" if spec["bits"] == 32 else "64"
        expected.update("__imp_" + prefix + n + suffix for n in ("_stat", "_fstat"))
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "kit"
        shutil.copytree(kit, work)
        invoke(work, "clang", "--target=" + profile.target, "-c", ROOT / "src/frame.S",
               "-o", "frame.obj")
        for lang in ("c", "c++"):
            command = [driver, "-x", lang, *flags, "-Iinclude", "-c", ROOT / "tests/mingw_client.c"]
            subprocess.run([*command, "-o", "consumer.obj"], cwd=work, check=True)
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
            external = check_sdk(work, driver, command, profile, prefix)
            for name in sorted(external):
                print(target, lang, prefix + name, "MinGW" if p3 else "msvcrt.dll")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--target", choices=targets(), required=True)
    parser.add_argument("--driver", required=True, help="Absolute path to target Clang wrapper")
    args = parser.parse_args()
    check(args.output.resolve(), args.target, args.driver)
