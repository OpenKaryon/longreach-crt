# SPDX-License-Identifier: MIT
"""Run the selected Windows CI suite with a fresh directory per process."""

import argparse
import csv
import json
import os
from pathlib import Path
import subprocess
import tempfile

from compiler import digest
from config import targets


FUNCTIONAL = {
    "positive": "positive checks",
    "binary_large": "large binary FILE",
    "file_modes": "native FILE modes",
    "find_time": "directory times",
    "calendar_locale": "calendar and locale",
    "native_locale": "native locale boundary",
    "seek_failure": "failed seek position",
    "stdio_lines": "wide lines",
    "wcsnlen": "h5_wcsnlen",
    "wide_ctype": "wide ctype direct/IAT",
}
SUITES = {
    "functional": {name: ["Longreach CRT " + label + " OK"]
                   for name, label in FUNCTIONAL.items()},
    "security": {"security": ["Bounds and invalid-parameter handler OK",
                              "File ACL and timestamp preservation OK",
                              "Thread isolation, detach and FILE locking OK"]},
}


def fixtures(directory):
    identity = subprocess.check_output(["whoami", "/user", "/fo", "csv", "/nh"])
    sid = next(csv.reader(identity.decode("ascii", "replace").splitlines()))[1]
    protected = directory / "protected.dat"
    protected.write_bytes(b"unchanged")
    (directory / "writable.dat").write_bytes(b"control")
    # Deny only FILE_WRITE_ATTRIBUTES on this file. Keep delete permission.
    subprocess.run(["icacls", str(protected), "/deny", "*" + sid + ":(WA)"],
                   check=True, stdout=subprocess.DEVNULL)
    return protected, protected.stat().st_mtime_ns


OPTIONAL = {
    "native_locale": {
        "SKIP native Japanese LC_CTYPE unavailable",
        "SKIP native Japanese LC_MONETARY unavailable",
        "SKIP native UTF-8 locale unavailable",
        "SKIP native UTF-8 LC_CTYPE unavailable",
    },
}


def check_output(stem, lines, expected):
    pending = OPTIONAL.get(stem, set()).copy()
    output = []
    skipped = 0
    for line in lines:
        if line.startswith("SKIP "):
            if line not in pending:
                raise ValueError(("unexpected or repeated skip", stem, line))
            pending.remove(line)
            skipped += 1
        else:
            output.append(line)
    if stem == "find_time":
        controls = {"OEM control: native fopen/_open selected OEM",
                    "OEM control: native fopen/_open selected ANSI"}
        if not output or output[0] not in controls:
            raise ValueError(("missing native OEM control", lines))
        output = output[1:]
    if output != expected:
        raise ValueError(("output mismatch", stem, expected, lines))
    return skipped


def check(directory, image, expected, security):
    if security:
        protected, timestamp = fixtures(directory)
    process = subprocess.run([str(image)], cwd=directory, timeout=90,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    lines = process.stdout.decode("ascii", "replace").splitlines()
    for line in lines:
        print("  " + line, flush=True)
    if process.returncode:
        raise ValueError(("exit status", process.returncode))
    skipped = check_output(image.stem, lines, expected)
    if security and (protected.read_bytes() != b"unchanged" or
                     protected.stat().st_mtime_ns != timestamp):
        raise ValueError("protected file changed")
    return skipped


def main():
    if os.name != "nt" or os.environ.get("GITHUB_ACTIONS") != "true":
        raise SystemExit("use a Windows GitHub Actions runner")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("suite", choices=SUITES)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    failures = []
    passed = skipped = 0
    for target, spec in targets().items():
        folder = args.root.resolve() / "positive" / target
        manifest = json.loads((folder / "manifest.json").read_text())
        if (manifest["target"], manifest["subsystem"]) != (spec["gnu"], spec["subsystem"]):
            raise ValueError(("wrong ABI", target))
        for stem, expected in SUITES[args.suite].items():
            image = folder / (stem + ".exe")
            print(target, image.name, flush=True)
            if digest(image) != manifest["sha256"][image.name]:
                raise ValueError(("probe digest differs", target, image.name))
            try:
                with tempfile.TemporaryDirectory() as tmp:
                    skipped += check(Path(tmp), image, expected, args.suite == "security")
                passed += 1
            except (OSError, ValueError, subprocess.SubprocessError) as error:
                print("FAILED", target, stem, error, flush=True)
                failures.append((target, stem))
    summary = f"{args.suite} - {passed} programs passed, {len(failures)} failed, {skipped} optional selections skipped"
    print(summary)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as report:
        print(summary, file=report)
    if failures:
        raise SystemExit(str(failures))


if __name__ == "__main__":
    main()
