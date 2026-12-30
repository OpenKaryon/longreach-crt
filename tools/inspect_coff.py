# SPDX-License-Identifier: MIT
"""Check COFF archive bytes, system imports and unwind records."""

import re
import subprocess

UNWIND_START = r"StartAddress: (?:\S+ )?\((0x[0-9a-fA-F]+)\)"

def inspect(invoke, out, profile, program, expected, *, native_callbacks=False):
    info = invoke(out, "llvm-readobj", "--file-headers", "--coff-imports", program)
    (out / (program + ".txt")).write_text(info)
    fields = dict(re.findall(r"^\s*(\w+): (.+)$", info, re.M))
    machine = int(fields["Machine"].split("(")[1].rstrip(")"), 0)
    version = tuple(map(int, profile["subsystem"].split(".")))
    if machine != int(profile["machine"], 0):
        raise ValueError("unexpected machine")
    for field in ("OperatingSystemVersion", "SubsystemVersion"):
        if (int(fields["Major" + field]), int(fields["Minor" + field])) != version:
            raise ValueError("wrong " + field)
    gui = program.endswith((".dll", ".pyd")) or program in ("gui.exe", "wgui.exe", "winmain.exe", "wwinmain.exe")
    subsystem = "IMAGE_SUBSYSTEM_WINDOWS_" + ("GUI" if gui else "CUI")
    if fields["Subsystem"].split()[0] != subsystem:
        raise ValueError(("wrong subsystem", program, fields["Subsystem"]))
    if profile["bits"] == 64:
        size = int(fields["ExceptionTableSize"], 0)
        if not size or size % 12:
            raise ValueError("missing or malformed x64 runtime function table")
        unwind = invoke(out, "llvm-readobj", "--unwind", program)
        (out / (program + ".unwind.txt")).write_text(unwind)
        if unwind.count("RuntimeFunction {") != size // 12:
            raise ValueError("unwind entry count mismatch")
        start = int(fields["ImageBase"], 0) + int(fields["AddressOfEntryPoint"], 0)
        addresses = re.findall(UNWIND_START, unwind)
        if len(addresses) != size // 12:
            raise ValueError("unparsed unwind start address")
        if program.endswith(".exe") and start not in {int(x, 0) for x in addresses}:
            raise ValueError("no unwind entry for the non-leaf executable startup")
    if native_callbacks:
        if program not in ("tls.exe", "gui.exe") or not int(fields["TLSTableSize"], 0):
            raise ValueError("expected native TLS on joined client")
    elif (program in ("tls.exe", "thread.exe", "lr-reload.dll", "shutdown.exe", "shutdown_env.exe")
            and int(fields["TLSTableSize"], 0)):
        raise ValueError("emulated TLS unexpectedly depends on native TLS")
    if int(fields["DelayImportDescriptorSize"], 0):
        raise ValueError("unexpected delay imports")
    imports = {}
    for line in info.splitlines():
        if line.strip().startswith("Name:"):
            dll = line.split()[1].lower()
            imports.setdefault(dll, [])
        if line.strip().startswith("Symbol:"):
            imports[dll].append(line.split()[1])
    if {dll: sorted(names) for dll, names in imports.items()} != expected:
        raise ValueError((program, imports))
    return imports


def check_members(bin_dir, out, library, members):
    for member in members:
        raw = subprocess.check_output([str(bin_dir / "llvm-ar"), "p", library, member],
                                      cwd=str(out))
        if raw != (out / member).read_bytes():
            raise ValueError("archive bytes differ for " + library + ":" + member)


def frame_symbol(bits, abi):
    if abi == "msvc":
        return "__chkstk"
    return "__alloca" if bits == 32 else "___chkstk_ms"


def require_function_unwind(invoke, out, spec, program, map_file, functions):
    """Require entries for selected non-leaf functions, including split members."""
    if spec["bits"] != 64:
        return
    listing = (out / map_file).read_text()
    unwind = invoke(out, "llvm-readobj", "--unwind", program)
    starts = {int(value, 16) for value in re.findall(UNWIND_START, unwind)}
    for function in functions:
        addresses = re.findall(r"^\s*\w+:\w+\s+" + re.escape(function) + r"\s+([0-9a-fA-F]+)\s", listing, re.M)
        if len(addresses) != 1 or int(addresses[0], 16) not in starts:
            raise ValueError((program, "missing non-leaf unwind coverage", function, addresses))
