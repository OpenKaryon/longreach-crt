# SPDX-License-Identifier: MIT
"""Link small positive probes against installed kits without modifying them."""

import argparse
import json
import os
import re
from pathlib import Path
import shutil
import tempfile

from abi import ConsumerProfile
from compiler import ROOT, digest, invoke, installed_cflags, implementation_flags, symbols
from config import targets
from providers import check_routes, routes
from inspect_coff import inspect


def build(output, name, spec, security=False):
    if security and os.environ.get("GITHUB_ACTIONS") != "true":
        raise ValueError("security checks require GitHub Actions")
    kit = output / "h5-libs" / name
    metadata = json.loads((kit / "libraries.json").read_text())
    proof = output / "positive" / name
    proof.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "client"
        shutil.copytree(kit, work)
        flags = installed_cflags(metadata)
        # Inspect calls compiled from the installed public declarations.
        calls = {"_strcoll_l", "_wcscoll_l", "_strxfrm_l", "_wcsxfrm_l", "_sscanf_l", "_iswctype_l"}
        prefix = "_" if spec["bits"] == 32 else ""
        # Check the alternative source branch without packaging its storage.
        invoke(work, "clang", *implementation_flags(flags), "-idirafter", ROOT / "include",
               ROOT / "src/timezone.cpp", "-o", "legacy-zone.obj")
        slots = {"__imp_" + prefix + label for label in ("timezone", "daylight", "tzname")}
        if not slots <= symbols(work, "--defined-only", ["legacy-zone.obj"]):
            raise ValueError(("missing legacy timezone aliases", name))
        for language in ("c", "c++"):
            mode = ["-x", language, "-std=" + ("c11" if language == "c" else "c++17")]
            base = [f for f in flags if f != "-std=c11"] + mode
            invoke(work, "clang", *base, ROOT / "tests/owner_header.c", "-o", "owner.obj")
            ConsumerProfile(spec).check_objects(invoke, work, ["owner.obj"])
            cleanup = {prefix + "lr_" + part + "_shutdown" for part in ("thread", "stdio", "locale")}
            if symbols(work, "--undefined-only", ["owner.obj"]) != cleanup:
                raise ValueError(("installed owner header", language))
            for indirect in (False, True):
                obj = "locale-header-%s-%d.obj" % (language.replace("+", "p"), indirect)
                options = base.copy()
                if indirect:
                    options.append("-DLR_LOCALE_INDIRECT")
                invoke(work, "clang", *options, ROOT / "tests/locale_header.c", "-o", obj)
                ConsumerProfile(spec).check_objects(invoke, work, [obj])
                expected = {("__imp_" if indirect else "") + prefix + name for name in calls}
                expected.add(prefix + "_wcreate_locale")
                if prefix + "_wcreate_locale" not in metadata["definitions"]:
                    raise ValueError("missing direct wide locale constructor")
                actual = symbols(work, "--undefined-only", [obj])
                if actual != expected:
                    raise ValueError(("installed locale header calls", language, indirect, sorted(actual ^ expected)))
        (work / "test-system.def").write_text("LIBRARY msvcrt.dll\nEXPORTS\n exit\n puts\n tmpfile\n native_close EXPORTAS fclose\n native_getws EXPORTAS fgetws\n native_putws EXPORTAS fputws\n native_seek EXPORTAS fseek\n native_tell EXPORTAS ftell\n native_setlocale EXPORTAS setlocale\n native_localeconv EXPORTAS localeconv\n native_snprintf EXPORTAS _snprintf\n native_open EXPORTAS fopen\n native_open_handle EXPORTAS _open_osfhandle\n native_fdopen EXPORTAS _fdopen\n native_first64 EXPORTAS _findfirst64\n native_status EXPORTAS _stat64\n native_fstatus EXPORTAS _fstat64\n native_wstatus EXPORTAS _wstat64\n native_get EXPORTAS fgetc\n native_unget EXPORTAS ungetc\n native_wopen EXPORTAS _wfopen\n native_error EXPORTAS ferror\n native_eof EXPORTAS feof\n _open\n _read\n _close\n")
        invoke(work, "llvm-dlltool", "-m", spec["dlltool"], "-k", "-d", "test-system.def", "-l", "test-system.lib")
        invoke(work, "clang", *flags, ROOT / "tests/positive.c", "-o", "positive.obj")
        ConsumerProfile(spec).check_objects(invoke, work, ["positive.obj"])
        invoke(work, "clang", "--target=" + spec["gnu"], "-march=" + spec["cpu"],
               "-nostdinc", "-c", ROOT / "src/frame.S", "-o", "frame.obj")
        kernel_sizes = {"CreatePipe": 16, "WriteFile": 20, "CreateFileW": 28,
                        "CloseHandle": 4, "DeleteFileW": 4, "DeviceIoControl": 32,
                        "SetEnvironmentVariableW": 8, "SetFileApisToOEM": 0, "SetFileApisToANSI": 0}
        junction_controls = {"CreateDirectoryW": 8, "RemoveDirectoryW": 4,
                             "GetFullPathNameW": 16, "SetFileTime": 16}
        kernel_sizes.update(junction_controls)
        if security:
            kernel_sizes.update(CreateThread=24, CreateEventW=16, SetEvent=4, GetExitCodeThread=8)
        kernel = ["LIBRARY kernel32.dll", "EXPORTS"]
        for symbol, size in sorted(kernel_sizes.items()):
            kernel.append(" " + symbol + ("@%d" % size if spec["bits"] == 32 else ""))
        (work / "test-kernel.def").write_text("\n".join(kernel) + "\n")
        invoke(work, "llvm-dlltool", "-m", spec["dlltool"], "-k", "-d", "test-kernel.def", "-l", "test-kernel.lib")
        common = ["/nodefaultlib", "/timestamp:0", "/subsystem:console," + spec["subsystem"]]
        invoke(work, "lld-link", *common, "/entry:positive_entry", "/out:positive.exe",
               "/map:positive.map", "positive.obj", "frame.obj", "test-system.lib", "@link.rsp")
        cpp = [f for f in flags if f != "-std=c11"] + ["-std=c++17", "-fno-exceptions", "-fno-rtti"]
        for obj, extra in (("direct.obj", []), ("indirect.obj", ["-DLR_INDIRECT"])):
            invoke(work, "clang", *cpp, *extra, ROOT / "tests/h5_wcsnlen.cpp", "-o", obj)
        invoke(work, "lld-link", *common, "/entry:h5_wcsnlen_entry", "/out:wcsnlen.exe",
               "/map:wcsnlen.map", "direct.obj", "indirect.obj", "frame.obj", "test-system.lib",
               (output / "wcsnlen" / name / "longreach-h5-wcsnlen.lib").resolve(), "@link.rsp")
        invoke(work, "clang", *flags, ROOT / "tests/stdio_lines.c", "-o", "stdio_lines.obj")
        invoke(work, "lld-link", *common, "/entry:stdio_lines_entry", "/out:stdio_lines.exe",
               "/map:stdio_lines.map", "stdio_lines.obj", "frame.obj", "test-system.lib", "@link.rsp")
        invoke(work, "clang", *flags, ROOT / "tests/seek_failure.c", "-o", "seek_failure.obj")
        invoke(work, "lld-link", *common, "/entry:seek_failure_entry", "/out:seek_failure.exe",
               "/map:seek_failure.map", "seek_failure.obj", "frame.obj", "test-system.lib", "@link.rsp")
        invoke(work, "clang", *flags, ROOT / "tests/native_locale.c", "-o", "native_locale.obj")
        invoke(work, "lld-link", *common, "/entry:native_locale_entry", "/out:native_locale.exe",
               "/map:native_locale.map", "native_locale.obj", "frame.obj", "test-system.lib", "@link.rsp")
        # The internal error mapping unit uses source headers. All other
        # clients, including the directory test itself, use installed files.
        invoke(work, "clang", *flags, "-idirafter", ROOT / "include",
               ROOT / "tests/path_errors.c", "-o", "path_errors.obj")
        ConsumerProfile(spec).check_objects(invoke, work, ["path_errors.obj"])
        for probe in ("file_modes", "binary_large", "find_time", "calendar_locale"):
            extra = ["path_errors.obj"] if probe == "find_time" else []
            invoke(work, "clang", *flags, ROOT / ("tests/" + probe + ".c"), "-o", probe + ".obj")
            invoke(work, "lld-link", *common, "/entry:" + probe + "_entry", "/out:" + probe + ".exe",
                   "/map:" + probe + ".map", probe + ".obj", *extra, "frame.obj",
                   "test-system.lib", "test-kernel.lib", "@link.rsp")
        invoke(work, "clang", *flags, ROOT / "tests/wide_ctype.c", "-o", "wide_ctype.obj")
        invoke(work, "clang", *flags, "-DLR_LOCALE_INDIRECT", "-Dwide_ctype_check=wide_ctype_indirect",
               ROOT / "tests/wide_ctype.c", "-o", "wide_ctype_iat.obj")
        invoke(work, "lld-link", *common, "/entry:wide_ctype_entry", "/out:wide_ctype.exe",
               "/map:wide_ctype.map", "wide_ctype.obj", "wide_ctype_iat.obj", "frame.obj", "test-system.lib", "@link.rsp")
        for probe, expected in routes(prefix, metadata["lconv_size"] == 152).items():
            rows = [line.split() for line in (work / (probe + ".map")).read_text().splitlines()]
            check_routes(rows, expected, prefix)
        allowed = {item["system_dll"]: {entry.split()[-1].split("@")[0] for entry in item["entries"]}
                   for item in metadata["imports"].values()}
        allowed["msvcrt.dll"].update({"exit", "puts", "tmpfile", "fclose", "fseek", "ftell", "fgetws", "fputws",
                                     "setlocale", "localeconv", "_snprintf", "fopen", "_open_osfhandle", "_fdopen"})
        file_mode_controls = {"SetFileApisToOEM", "SetFileApisToANSI", *junction_controls}
        allowed["kernel32.dll"].update(set(kernel_sizes) - file_mode_controls)
        record = dict(target=spec["gnu"], subsystem=spec["subsystem"], sha256={}, imports={})
        probes = ["positive", "wcsnlen", "stdio_lines", "seek_failure", "native_locale",
                  "file_modes", "binary_large", "wide_ctype", "find_time", "calendar_locale"]
        if security:
            invoke(work, "clang", *flags, ROOT / "tests/security/windows.c", "-o", "security.obj")
            ConsumerProfile(spec).check_objects(invoke, work, ["security.obj"])
            invoke(work, "lld-link", *common, "/entry:security_entry", "/out:security.exe",
                   "/map:security.map", "security.obj", "frame.obj", "test-system.lib",
                   "test-kernel.lib", "@link.rsp")
            probes.append("security")
        for stem in probes:
            image = stem + ".exe"
            raw = invoke(work, "llvm-readobj", "--coff-imports", image)
            imported = {}
            for group in raw.split("Import {")[1:]:
                dll = re.search(r"^  Name: (\S+)", group, re.M).group(1).lower()
                entries = sorted(re.findall(r"^  Symbol: (\S+) \(", group, re.M))
                permitted = allowed.get(dll, set())
                if stem == "file_modes" and dll == "msvcrt.dll":
                    permitted = permitted | {"_fstat64", "_read", "_close"}
                    if "_fstat64" not in entries:
                        raise ValueError("missing native pipe status control")
                if stem == "find_time" and dll == "kernel32.dll":
                    permitted = permitted | file_mode_controls
                    if not file_mode_controls | {"AreFileApisANSI"} <= set(entries):
                        raise ValueError("missing file API mode controls")
                if stem == "wide_ctype" and dll == "msvcrt.dll" and "iswctype" not in entries:
                    raise ValueError("missing native wide classification control")
                if stem == "find_time" and dll == "msvcrt.dll":
                    controls = {"_findfirst64", "_stat64", "_wstat64", "fopen", "fgetc", "fclose",
                                "_wfopen", "ferror", "feof", "_open", "_read", "_close"}
                    permitted = permitted | controls
                    if not controls <= set(entries):
                        raise ValueError(("missing native path controls", controls - set(entries)))
                if dll in imported or dll not in allowed or not set(entries) <= permitted:
                    raise ValueError(("unexpected probe imports", image, dll, entries))
                imported[dll] = entries
            dlls = {"msvcrt.dll"} if stem == "wcsnlen" else {"msvcrt.dll", "kernel32.dll"}
            if set(imported) != dlls:
                raise ValueError(("probe DLL set", image, imported))
            inspect(invoke, work, spec, image, imported)
            record["imports"][image] = imported
            suffixes = [".exe", ".map", ".exe.txt"]
            if spec["bits"] == 64:
                suffixes.append(".exe.unwind.txt")
            for suffix in suffixes:
                path = stem + suffix
                shutil.copyfile(work / path, proof / path)
                record["sha256"][path] = digest(proof / path)
        (proof / "manifest.json").write_text(json.dumps(record, sort_keys=True, indent=2) + "\n")
    print(name, "linked", ", ".join(probes), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--github-security", action="store_true", help="include the GitHub-only Windows suite")
    args = parser.parse_args()
    for name, spec in targets().items():
        build(args.output.resolve(), name, spec, args.github_security)


if __name__ == "__main__":
    main()
