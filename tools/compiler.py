# SPDX-License-Identifier: MIT
"""Linux LLVM invocation and deterministic COFF package helpers."""

import hashlib
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BIN = Path(os.environ.get("LLVM_BIN", "/usr/bin"))
ARCHIVE = "longreach-consumer.lib"

def unique_imports(pairs):
    result = {}
    for symbol, size in pairs:
        if symbol in result:
            raise ValueError(("duplicate kernel32 import", symbol))
        result[symbol] = size
    return result


def invoke(directory, tool, *args):
    return subprocess.check_output([str(BIN / tool)] + list(map(str, args)),
                                   cwd=str(directory), universal_newlines=True)


def cflags(profile, abi):
    target = profile[abi]
    flags = ["--target=" + target, "-march=" + profile["cpu"], "-std=c11",
             "-ffreestanding", "-fno-builtin", "-nostdinc", "-I" + str(ROOT / "include"),
             "-D_WIN32_WINNT=" + profile["winver"], "-Wall", "-Wextra", "-Werror",
             "-mno-incremental-linker-compatible", "-Os", "-c"]
    if profile["bits"] == 32:
        flags.extend(["-mno-sse", "-mno-sse2", "-ffunction-sections", "-fdata-sections"])
    else:
        # With this lld-link profile, split sections lost their x64 unwind
        # records at final link. Keep a single text section per object.
        flags.append("-fasynchronous-unwind-tables")
    ldbl = 8 if abi == "msvc" else (12 if profile["bits"] == 32 else 16)
    flags.extend(["-DEXPECT_BITS=" + str(profile["bits"]), "-DEXPECT_LDBL=" + str(ldbl)])
    return flags


def implementation_flags(client_flags):
    """Build the freestanding implementation independently of C client flags."""
    return [flag for flag in client_flags if flag != "-std=c11"] + [
        "-std=c++23", "-fno-exceptions", "-fno-rtti",
        "-Wglobal-constructors", "-Wexit-time-destructors", "-Wc99-extensions",
    ]


def digest(path):
    # Link maps and emulator images can be much larger than the other
    # package inputs. Keep the memory cost independent of file size.
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(chunk)
    return result.hexdigest()


def symbols(out, flag, members):
    lines = invoke(out, "llvm-nm", "-g", flag, "-j", *members).splitlines()
    return {entry for entry in lines if entry and not entry.endswith(":")}


def installed_cflags(record):
    """Use the copied kit headers regardless of the recorded source root."""
    flags = list(record["cflags"])
    includes = [i for i, flag in enumerate(flags) if flag.startswith("-I")]
    if len(includes) != 1 or flags[includes[0]] == "-I":
        raise ValueError("expected one joined -Ipath project include directory")
    flags[includes[0]] = "-Iinclude"
    return flags
