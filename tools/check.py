# SPDX-License-Identifier: MIT
"""Link small positive probes against installed kits without modifying them."""

import argparse
import json
from pathlib import Path
import shutil
import tempfile

from abi import ConsumerProfile
from compiler import ROOT, digest, invoke, installed_cflags
from config import targets
from inspect_coff import inspect


def build(output, name, spec):
    kit = output / "h5-libs" / name
    metadata = json.loads((kit / "libraries.json").read_text())
    proof = output / "positive" / name
    proof.mkdir(parents=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "client"
        shutil.copytree(kit, work)
        flags = installed_cflags(metadata)
        (work / "test-system.def").write_text("LIBRARY msvcrt.dll\nEXPORTS\n exit\n puts\n tmpfile\n native_close EXPORTAS fclose\n")
        invoke(work, "llvm-dlltool", "-m", spec["dlltool"], "-k", "-d", "test-system.def", "-l", "test-system.lib")
        invoke(work, "clang", *flags, ROOT / "tests/positive.c", "-o", "positive.obj")
        ConsumerProfile(spec).check_objects(invoke, work, ["positive.obj"])
        invoke(work, "clang", "--target=" + spec["gnu"], "-march=" + spec["cpu"],
               "-nostdinc", "-c", ROOT / "src/frame.S", "-o", "frame.obj")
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
        record = dict(target=spec["gnu"], subsystem=spec["subsystem"], sha256={})
        for stem in ("positive", "wcsnlen", "stdio_lines"):
            image = stem + ".exe"
            for suffix in (".exe", ".map"):
                path = stem + suffix
                shutil.copyfile(work / path, proof / path)
                record["sha256"][path] = digest(proof / path)
        (proof / "manifest.json").write_text(json.dumps(record, sort_keys=True, indent=2) + "\n")
    print(name, "three positive probes linked", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    for name, spec in targets().items():
        build(args.output.resolve(), name, spec)


if __name__ == "__main__":
    main()
