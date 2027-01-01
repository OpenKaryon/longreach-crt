# SPDX-License-Identifier: MIT
"""Compile and link C and C++ clients using an existing MinGW Clang driver."""

import argparse
import json
import hashlib
import tarfile
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from abi import ConsumerProfile
from compiler import ROOT, invoke, symbols
from config import targets
from providers import check_routes, owner, routes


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


def check_joint(work, driver, command, profile, prefix, providers, external):
    # Keep real startup and default libraries. The explicit kit precedes
    # implicit runtime libraries from the driver. Inspect the final image.
    subprocess.run([*command[:-1], ROOT / "tests/mingw_runtime.c", "-o", "runtime.obj"],
                   cwd=work, check=True)
    profile.check_objects(invoke, work, ["runtime.obj"])
    runtime = {}
    for group in routes(prefix, profile.lconv_size == 152).values():
        runtime.update(group)
    missing = runtime.keys() - symbols(work, "--undefined-only", ["runtime.obj"])
    if missing:
        raise ValueError(("missing runtime references", sorted(missing)))
    subprocess.run([driver, "runtime.obj", "consumer.obj", "external.obj", "@link.rsp",
                    "-Wl,--no-gc-sections,--no-demangle,--Xlink=/map:joint.map",
                    "-o", "joint.exe"], cwd=work, check=True)
    rows = [line.split() for line in (work / "joint.map").read_text().splitlines()]
    check_routes(rows, runtime, prefix)
    for name, provider in providers.items():
        if owner(rows, name) != provider:
            raise ValueError(("joint provider changed", name, provider, owner(rows, name)))
    raw = invoke(work, "llvm-readobj", "--coff-imports", "joint.exe")
    imports = {s.lower() for s in re.findall(r"^  Name: (\S+)", raw, re.M)}
    if imports != {"kernel32.dll", "msvcrt.dll"}:
        raise ValueError(("joint DLLs", imports))
    native = set(re.findall(r"Symbol: (\w+)", raw))
    selected = {"getc", "putc", "fread", "fwrite", "wcrtomb_s", "localeconv", "_iswctype_l"}
    # The LR adapters still call the native block I/O and locale providers.
    if native & selected != {"fread", "fwrite", "localeconv"}:
        raise ValueError(("unexpected joint native routes", sorted(native & selected)))
    if profile.lconv_size == 152:
        # Check the wrapper's direct dependency and its final provider.
        member = "lib64_libmsvcrt_common_a-stat64.o"
        path = subprocess.check_output([driver, "-print-file-name=libmsvcrt.a"],
                                       cwd=work, universal_newlines=True).strip()
        refs = invoke(work, "llvm-nm", "--undefined-only", "-A", path)
        if not re.search(re.escape(":" + member + ":") + r"\s+U _stat64$", refs, re.M):
            raise ValueError("unverified MinGW stat64 dependency")
        if (owner(rows, "stat64") != "libmsvcrt:" + member or
                owner(rows, "_stat64") != "longreach-consumer:narrow_status.obj" or
                re.search(r"Symbol: _stat64\s", raw)):
            raise ValueError("unexpected joint stat64 route")
    else:
        for name in external:
            if owner(rows, prefix + name).lower() != "libmsvcrt:msvcrt.dll":
                raise ValueError(("joint calendar provider", name))
    if owner(rows, prefix + "fclose") != "longreach-stdio-iat:stdio_iat.obj":
        raise ValueError("unexpected joint close provider")
    for op in ("fgetpos", "fsetpos"):
        if owner(rows, prefix + op) != "longreach-stdio-iat:stdio_cookie.obj":
            raise ValueError(("joint cookie provider", op))
    return runtime


def check(output, target, driver, save_clients=None, cxx_driver=None):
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
            providers = {name: owner(rows, name) for name in sorted(expected)}
            for name, provider in providers.items():
                if not provider.startswith("longreach-"):
                    raise ValueError((target, lang, "unexpected provider", name, provider))
                print(target, lang, name, provider)
            external = check_sdk(work, driver, command, profile, prefix)
            runtime = check_joint(work, driver, command, profile, prefix, providers, external)
            for name in sorted(runtime):
                print(target, lang, name, runtime[name])
            if save_clients:
                dest = save_clients / target
                dest.mkdir(parents=True, exist_ok=True)
                for suffix in (".exe", ".map"):
                    path = dest / ("joint-" + lang.replace("++", "xx") + suffix)
                    with path.open("xb") as out:
                        out.write((work / ("joint" + suffix)).read_bytes())
            for name in sorted(external):
                print(target, lang, prefix + name, "MinGW" if p3 else "msvcrt.dll")

        if cxx_driver:
            command = [cxx_driver, "-std=c++23", "-fno-exceptions", *flags, "-Iinclude"]
            subprocess.run([*command, "-c", ROOT / "tests/codecvt_client.cpp", "-o", "codecvt.obj"],
                           cwd=work, check=True)
            profile.check_objects(invoke, work, ["codecvt.obj"])
            trace = subprocess.check_output(
                [cxx_driver, "codecvt.obj", "@link.rsp",
                 "-Wl,--no-demangle,--Xlink=/verbose,--Xlink=/reproduce:codecvt-link.tar,--Xlink=/map:codecvt.map", "-o", "codecvt.exe"],
                cwd=work, stderr=subprocess.STDOUT, universal_newlines=True)
            (work / "codecvt.trace").write_text(trace)
            expected_inputs = {Path(path).name: digest for path, digest in record["sha256"].items()
                               if path.startswith("lib/") and path.endswith(".lib")}
            checked_inputs = {}
            with tarfile.open(work / "codecvt-link.tar") as archive:
                for member in archive.getmembers():
                    leaf = Path(member.name).name
                    if member.isfile() and leaf in expected_inputs:
                        digest = hashlib.sha256(archive.extractfile(member).read()).hexdigest()
                        if digest != expected_inputs[leaf]:
                            raise ValueError(("codecvt linked another kit", member.name, digest))
                        checked_inputs[member.name] = digest
            if {Path(path).name for path in checked_inputs} != set(expected_inputs):
                raise ValueError("incomplete codecvt input archive proof")
            (work / "codecvt-inputs.json").write_text(json.dumps(checked_inputs, sort_keys=True, indent=2))
            rows = [line.split() for line in (work / "codecvt.map").read_text().splitlines()]
            expected = {"__imp_" + prefix + "wcrtomb_s":
                        "longreach-compat-iat:h5_wcrtomb.obj"}
            check_routes(rows, expected, prefix)
            raw = invoke(work, "llvm-readobj", "--coff-imports", "codecvt.exe")
            imports = {s.lower() for s in re.findall(r"^  Name: (\S+)", raw, re.M)}
            required = {"kernel32.dll", "msvcrt.dll"}
            # The external C++ runtime can retain YY-Thunks diagnostics.
            # These OS modules are client dependencies, outside the CRT kit.
            allowed = required | ({"user32.dll", "psapi.dll"} if target.startswith("xp-") else set())
            if not required <= imports <= allowed:
                raise ValueError(("codecvt DLLs", imports))
            if save_clients:
                for suffix in (".exe", ".map", ".trace", "-inputs.json"):
                    shutil.copyfile(work / ("codecvt" + suffix), dest / ("codecvt" + suffix))
            print(target, "C++23 codecvt linked with external standard library")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--target", choices=targets(), required=True)
    parser.add_argument("--driver", required=True, help="Absolute path to target Clang wrapper")
    parser.add_argument("--save-clients", type=Path, help="New output for joint EXEs and maps")
    parser.add_argument("--cxx-driver", help="Optional matching C++ driver for codecvt and wofstream")
    args = parser.parse_args()
    check(args.output.resolve(), args.target, args.driver, args.save_clients, args.cxx_driver)
