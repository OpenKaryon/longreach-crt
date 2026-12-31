# SPDX-License-Identifier: MIT
"""Use the release producer name for two builds of Clang 21.1.8.

The official Linux tarball includes a Git suffix in S_COMPILE3. The same
release built from a source tarball omits it. Only accept the exact no-debug
CodeView records used by our COFF kits. All package digests remain mandatory.
"""

import os
import struct
import zlib

RELEASE = "clang version 21.1.8"
OFFICIAL = RELEASE + " (https://github.com/llvm/llvm-project 2078da43e25a4623cab2d0d60decddf709aaea28)"


def enabled():
    return os.environ.get("LR_LLVM_RELEASE_METADATA") == "1"


def compiler_name(banner):
    if not enabled():
        return banner
    if banner != OFFICIAL:
        raise ValueError(("expected the pinned upstream LLVM build", banner))
    print("CodeView release metadata for", banner, flush=True)
    return RELEASE


def records(machine, producer):
    # C13 symbols subsection containing an unnamed S_OBJNAME and S_COMPILE3.
    cpu = {0x14c: 7, 0x8664: 0xd0}[machine]
    obj = struct.pack("<HHII", 10, 0x1101, 0, 0)
    body = struct.pack("<HI9H", 0x113c, 1, cpu, 21, 1, 8, 0, 21018, 0, 0, 0)
    body += producer.encode("ascii") + b"\0"
    body += bytes(-(2 + len(body)) % 4)
    symbols = obj + struct.pack("<H", len(body)) + body
    return struct.pack("<III", 4, 0xf1, len(symbols)) + symbols


def checksum(data):
    return zlib.crc32(data, 0xffffffff) ^ 0xffffffff


def normalize(data):
    machine, count, _, symbols, entries, optional, _ = struct.unpack_from("<HHIIIHH", data)
    if optional or machine not in (0x14c, 0x8664):
        raise ValueError("expected an ordinary i386 or AMD64 COFF object")
    headers = range(20, 20 + 40 * count, 40)
    section, = [h for h in headers if data[h:h+8] == b".debug$S"]
    size, start, reloc, lines, nr, nl, flags = struct.unpack_from("<IIIIHHI", data, section + 16)
    old = records(machine, OFFICIAL)
    new = records(machine, RELEASE)
    end = start + size
    if (size != len(old) or data[start:end] != old or flags != 0x42300040
            or reloc or lines or nr or nl or start < headers.stop or end > symbols):
        raise ValueError("unexpected CodeView record layout")

    # COFF stores absolute file offsets for the symbol table, section
    # contents, relocations and line tables. Their payloads are unchanged.
    result = bytearray(data)
    for field in [8] + [h + offset for h in headers for offset in (20, 24, 28)]:
        value, = struct.unpack_from("<I", data, field)
        if value >= end:
            struct.pack_into("<I", result, field, value - len(old) + len(new))
    struct.pack_into("<I", result, section + 16, len(new))

    # Require the matching static section symbol and its auxiliary record.
    number = headers.index(section) + 1
    key = struct.pack("<8sIhHBB", b".debug$S", 0, number, 0, 3, 1)
    symbol, = [p for p in range(symbols, symbols + entries * 18, 18)
               if data[p:p+18] == key]
    if struct.unpack_from("<III", data, symbol + 18) != (size, 0, checksum(old)):
        raise ValueError("unexpected CodeView section definition")
    struct.pack_into("<III", result, symbol + 18, len(new), 0, checksum(new))
    result[start:end] = new
    return result


def release_object(path):
    if enabled():
        path.write_bytes(normalize(path.read_bytes()))
