# SPDX-License-Identifier: MIT
"""Build the three compact system CRT compatibility packages."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile

sys.dont_write_bytecode = True

import config as h5_kit
from compiler import BIN, ROOT, ARCHIVE, cflags, invoke, unique_imports
from codeview import compiler_name, release_object
from compiler import digest, symbols, implementation_flags
from inspect_coff import check_members, frame_symbol, inspect, require_function_unwind
from abi import ConsumerProfile

# Explicit membership prevents future full H5 additions entering the Qt kit.
CORE = """buffer borrow_handle borrow_utc borrow_local calendar_tls case collate ctype ctype_state
decimal descriptor difference dos_error error_code find integer invalid locale locale_snapshot
localtime make_time mbtowc metadata number offset path_encoding pathstat narrow_status
region_names regions scan seek stream thread_hooks thread_mode time time_text consumer_zone
utime wcrtomb character ctype_select date_hook date_nls""".split()
HEADERS = """base calendar errors file_contract files gnu_abi gnu_lconv h5 lconv locale stream types""".split()
NATIVE = set("malloc free _aligned_malloc _aligned_free fprintf fwprintf vfprintf vfwprintf".split())
BANNED = re.compile(r"printf|lr_(?:v?format|render|repeat|lead|output_mode)|"
                    r"^_*(?:aligned_.*|malloc|calloc|realloc|recalloc|free|msize|expand|"
                    r"w?popen|pclose|(?:begin|end)thread(?:ex)?|lr_start_thread|"
                    r"CreateThread|ExitThread|TerminateThread)$", re.I)


def groups(profile):
    core = CORE.copy()
    if profile.time_bits == 32:
        core.extend(["gnu_files", "h5_stat"])
    if profile.lconv_size == 152:
        core.append("h5_lconv")
    return {
        "longreach-compat-iat.lib": ["compat_iat", "compat_calendar", "h5_compact", "h5_wcrtomb",
                                     "compat_locale", "compat_error"],
        "longreach-locale-iat.lib": ["locale_iat"],
        "longreach-stdio-iat.lib": ["stdio_iat", "stdio_cookie", "stdio_status", "stdio_char", "stdio_wchar"],
        ARCHIVE: core,
    }


def compile_static(work, profile, flags):
    members, archives = {}, {}
    for library, stems in groups(profile).items():
        objects = []
        for stem in stems:
            obj = stem + ".obj"
            source = "src/" + ("timezone" if stem == "consumer_zone" else stem) + ".cpp"
            extra = ["-fdata-sections"] if library != ARCHIVE or stem == "gnu_files" else []
            if stem == "consumer_zone":
                extra.append("-DLR_CONSUMER_ZONE")
            invoke(work, "clang", *flags, *extra, ROOT / source, "-o", obj)
            release_object(work / obj)
            members[obj] = dict(source=source, source_sha256=digest(ROOT / source),
                                extra_flags=extra, sha256=digest(work / obj))
            objects.append(obj)
        invoke(work, "llvm-ar", "rcsD", library, *objects)
        if invoke(work, "llvm-ar", "t", library).splitlines() != objects:
            raise ValueError(library)
        check_members(BIN, work, library, objects)
        archives[library] = objects
    profile.check_objects(invoke, work, members)
    return archives, members


def surface(work, spec, members):
    # Include internal functions as well as direct and imported definitions.
    lines = invoke(work, "llvm-nm", "-j", "--defined-only", *members).splitlines()
    names = {re.sub(r"@\d+$", "", n.replace("__imp_", "")) for n in lines}
    # Keep the COFF check and also inspect unqualified C++ function names.
    # Restrict matches to callables, not template arguments such as &free.
    readable = invoke(work, "llvm-nm", "--demangle", "-j", "--defined-only", *members)
    names.update(re.findall(r"\b([A-Za-z_]\w*)\s*(?=[(<])", readable))
    rejected = sorted(n for n in names if BANNED.search(n))
    if rejected:
        raise ValueError(("forbidden static definitions", rejected))
    defined = symbols(work, "--defined-only", list(members))
    prefix = "_" if spec["bits"] == 32 else ""
    needed = {prefix + s for s in ("_configthreadlocale", "_create_locale", "_free_locale",
              "_lock_file", "_unlock_file", "_set_invalid_parameter_handler", "memmove_s",
              "_ftelli64", "_fseeki64", "_sscanf_l", "_iswctype_l")}
    needed |= {"__imp_" + n for n in needed}
    needed |= {prefix + s for s in ("lr_thread_detach", "lr_thread_shutdown",
                                    "lr_stdio_shutdown", "lr_locale_shutdown")}
    if not needed <= defined:
        raise ValueError(("missing compact ABI", sorted(needed - defined)))
    native_only = {prefix + s for s in ("setlocale", "_wsetlocale")}
    native_only |= {"__imp_" + s for s in list(native_only)}
    if native_only & defined:
        raise ValueError(("implicit locale must remain native", sorted(native_only & defined)))
    outside = symbols(work, "--undefined-only", list(members)) - defined
    frame = frame_symbol(spec["bits"], "gnu")
    return sorted(defined), sorted(outside - {frame}), frame if frame in outside else None


def check_abi(name, defined, references, frame, work, members):
    """Pin C names independently of implementation and archive hashes.

    Hash the sorted, LF-separated llvm-nm names without a final newline.
    Keep the host stack probe separate from system imports.
    """
    contract = json.loads((ROOT / "tests/abi.json").read_text())["targets"][name]
    # Require the added direct and import names and check old names against
    # the unchanged C baseline, including the original per-object owners.
    added = contract.get("additional_definitions", {})
    original = list(defined)
    for symbol in added:
        original.remove(symbol)
    system = list(references)
    for symbol in contract.get("additional_system_references", []):
        system.remove(symbol)
    for key, names in (("definitions", original), ("system_references", system)):
        actual = hashlib.sha256("\n".join(names).encode("utf-8")).hexdigest()
        if contract[key] != actual:
            raise ValueError((name, key, "ABI drift", actual))
    # Preserve the C baseline's per-object providers and consumers too.
    # A kit-wide set cannot detect a symbol moving between archive members.
    for kind in ("defined", "undefined"):
        rows = invoke(work, "llvm-nm", "-g", "-A", "-j", "--" + kind + "-only", *sorted(members))
        lines = rows.splitlines()
        if kind == "defined":
            for symbol, owner in added.items():
                lines.remove(owner + ": " + symbol)
        else:
            for symbol, owners in contract.get("additional_references", {}).items():
                for owner in ([owners] if isinstance(owners, str) else owners):
                    lines.remove(owner + ": " + symbol)
        actual = hashlib.sha256("\n".join(sorted(lines)).encode()).hexdigest()
        if contract["member_" + kind] != actual:
            raise ValueError((name, "object symbol drift", kind, actual))
    if contract["external_frame"] != frame:
        raise ValueError((name, "host stack probe changed", frame))


def system(work, spec, refs):
    # Generate import records only for dependencies and the native pairs
    # exercised by the client. Never link a foreign implementation object.
    kernel = json.loads((ROOT / "imports/kernel32.json").read_text(), object_pairs_hook=unique_imports)
    crt = {line.split()[0]: line.strip() for line in (ROOT / "imports/msvcrt.def").read_text().splitlines()[2:]
           if line.strip()}
    crt.update({name: name for name in NATIVE | {"setlocale", "_wsetlocale", "localeconv"}})
    needed = set(NATIVE) | {"setlocale", "_wsetlocale"}
    if not spec.get("h5_wide"):
        needed.add("localeconv")
    for symbol in refs:
        name = symbol[6:] if symbol.startswith("__imp_") else symbol
        needed.add(name[1:] if spec["bits"] == 32 else name)
    available = {name + ("@%d" % size if spec["bits"] == 32 else "") for name, size in kernel.items()}
    lines = {"kernel32.dll": sorted(needed & available),
             "msvcrt.dll": [crt[n] for n in sorted(needed - available)]}
    result = {}
    for lib, (dll, source) in h5_kit.IMPORTS.items():
        path = work / (dll.split(".")[0] + ".def")
        path.write_text("LIBRARY " + dll + "\nEXPORTS\n    " + "\n    ".join(lines[dll]) + "\n")
        invoke(work, "llvm-dlltool", "-m", spec["dlltool"], "-k", "-d", path.name, "-l", lib)
        result[lib] = dict(system_dll=dll, source=source, source_sha256=digest(ROOT / source),
                           definition_sha256=digest(path), entries=lines[dll])
    missing = set(refs) - symbols(work, "--defined-only", list(result))
    if missing:
        raise ValueError(("unresolved project references", sorted(missing)))
    return result


def link(kit, proof, spec, profile, data):
    # No test object, host stack helper or link map goes into the kit.
    proof.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "client"
        shutil.copytree(kit, work)
        flags = ["-Iinclude" if s == "-I" + str(ROOT / "include") else s for s in data["cflags"]]
        invoke(work, "clang", *flags, ROOT / "tests/h5_compact.c", "-o", "caller.obj")
        profile.check_objects(invoke, work, ["caller.obj"])
        inputs = ["caller.obj"]
        if data["external_frame"]:
            invoke(work, "clang", "--target=" + profile.target, "-march=" + spec["cpu"],
                   "-nostdinc", "-c", ROOT / "src/frame.S", "-o", "frame.obj")
            inputs.append("frame.obj")
        # Keep the caller's .drectve section limited to the two ABI tags.
        invoke(work, "lld-link", "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
               "/export:compact_client", "/export:compact_owner",
               "/subsystem:windows," + spec["subsystem"], "/map:compact.map", "/out:compact.dll",
               *inputs, "@link.rsp")
        pe = invoke(work, "llvm-readobj", "--coff-imports", "compact.dll")
        imported = {}
        for group in pe.split("Import {")[1:]:
            dll = re.search(r"^  Name: (\S+)", group, re.M).group(1).lower()
            names = sorted(re.findall(r"^  Symbol: (\S+) \(", group, re.M))
            entries = data["imports"]["os-" + dll.split(".")[0] + ".lib"]["entries"]
            allowed = {entry.split()[-1].split("@")[0] for entry in entries}
            if dll in imported or not set(names) <= allowed:
                raise ValueError((dll, names))
            imported[dll] = names
        if set(imported) != {"msvcrt.dll", "kernel32.dll"} or not NATIVE <= set(imported["msvcrt.dll"]):
            raise ValueError(("native owners", imported))
        inspect(invoke, work, spec, "compact.dll", imported)
        require_function_unwind(invoke, work, spec, "compact.dll", "compact.map", {"memmove_s"})
        for file in ("compact.map", "compact.dll", "compact.dll.txt"):
            shutil.copyfile(work / file, proof / file)
        (proof / "imports.json").write_text(json.dumps(imported, sort_keys=True, indent=2) + "\n")


def package(root, name, spec):
    profile = ConsumerProfile(spec)
    flags = cflags(spec, "gnu") + profile.flags
    kit = root / "h5-libs" / name
    (kit / "lib").mkdir(parents=True)
    (kit / "include/longreach").mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        archives, members = compile_static(work, profile, implementation_flags(flags))
        defined, refs, frame = surface(work, spec, members)
        check_abi(name, defined, refs, frame, work, members)
        imports = system(work, spec, refs)
        files = {path: work / Path(path).name for path in h5_kit.ORDER}
        if set(files.values()) != {work / lib for lib in list(archives) + list(imports)}:
            raise ValueError("compact response file membership")
        for stem in HEADERS:
            src = "compact_stream" if stem == "stream" else stem
            files["include/longreach/" + stem + ".h"] = ROOT / "include/longreach" / (src + ".h")
        files["LICENSE"] = ROOT / "LICENSE"
        (work / "link.rsp").write_text("\n".join(h5_kit.ORDER) + "\n")
        files["link.rsp"] = work / "link.rsp"
        for path, source in files.items():
            shutil.copyfile(source, kit / path)
        data = dict(variant="compact", target=profile.target, subsystem=spec["subsystem"],
                    consumer_profile=profile.name, file_abi=profile.tag, lconv_size=profile.lconv_size,
                    compiler=compiler_name(invoke(ROOT, "clang", "--version").splitlines()[0]), cflags=flags,
                    implementation_flags=implementation_flags(flags),
                    archives=archives, members=members, link_order=h5_kit.ORDER, imports=imports,
                    external_frame=frame, system_references=refs, definitions=defined,
                    sha256={path: digest(source) for path, source in files.items()})
    manifest = kit / "libraries.json"
    manifest.write_text(json.dumps(data, sort_keys=True, indent=2) + "\n")
    installed = json.loads(manifest.read_text())
    profile.check(installed)
    h5_kit.check_floor(spec, installed, "cflags")
    actual = {p.relative_to(kit).as_posix(): digest(p) for p in kit.rglob("*")
              if p.is_file() and p != manifest}
    if actual != installed["sha256"]:
        raise ValueError(("installed compact kit", name))
    link(kit, root / "proof" / name, spec, profile, installed)
    print(name, profile.tag, profile.lconv_size, len(members), "objects", digest(manifest), flush=True)


def main(legacy=False):
    parser = argparse.ArgumentParser(description=__doc__)
    if legacy:
        parser.add_argument("output", type=Path)
    else:
        parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--target", action="append", choices=sorted(h5_kit.targets()))
    args = parser.parse_args()
    targets = h5_kit.targets()
    selected = args.target or list(targets)
    failures = []
    for name in dict.fromkeys(selected):
        try:
            package(args.output.resolve(), name, targets[name])
        except Exception as error:
            print(name, error, file=sys.stderr)
            failures.append(name)
    if failures:
        raise SystemExit("Failed packages " + ", ".join(failures))
