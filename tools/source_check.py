# SPDX-License-Identifier: MIT
"""Check syntax, source notices and incorporated host-tool digests."""

import ast
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    files = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0")
    count = 0
    for name in filter(None, files):
        path = ROOT / name
        data = path.read_bytes()
        if path.suffix in (".c", ".cpp", ".h", ".hpp", ".inc", ".S", ".py", ".yml"):
            if b"SPDX-License-Identifier: MIT" not in data[:250]:
                raise ValueError((name, "missing MIT declaration"))
            count += 1
        if path.suffix == ".py":
            ast.parse(data.decode(), filename=name)
    registry = json.loads((ROOT / "provenance.json").read_text())
    for item in registry["incorporated_files"]:
        digest = hashlib.sha256((ROOT / item["local_path"]).read_bytes()).hexdigest()
        if digest != item["upstream_sha256"] or item["spdx"] != "MIT":
            raise ValueError((item["local_path"], "incorporated file changed"))
        notice = (ROOT / item["notice_path"]).read_text()
        if item["copyright"] not in notice or "Permission is hereby granted" not in notice:
            raise ValueError((item["notice_path"], "missing complete notice"))
    print(count, "source notices and all Python syntax verified")


if __name__ == "__main__":
    main()
