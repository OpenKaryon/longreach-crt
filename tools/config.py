# SPDX-License-Identifier: MIT
"""Stable package names and target OS floors used by Longreach Qt."""

import json
from compiler import ROOT, ARCHIVE

ADAPTERS = ("compat", "locale", "stdio")
STATIC = ["longreach-" + family + "-iat.lib" for family in ADAPTERS] + [ARCHIVE]
IMPORTS = {"os-msvcrt.lib": ("msvcrt.dll", "imports/msvcrt.def"),
           "os-kernel32.lib": ("kernel32.dll", "imports/kernel32.json")}
ORDER = ["lib/" + name for name in STATIC + list(IMPORTS)]

def check_floor(spec, data, flags):
    version = [f for f in data.get(flags, []) if f.startswith("-D_WIN32_WINNT=")]
    # Standard clients record the floor via the checked kit digest and
    # compiler flags. Keep their existing manifests reproducible.
    floor = data.get("subsystem")
    if floor is None and flags == "client_flags" and spec["subsystem"] in ("5.01", "6.01"):
        floor = spec["subsystem"]
    if floor != spec["subsystem"] or version != ["-D_WIN32_WINNT=" + spec["winver"]]:
        raise ValueError("H5 kit and client must target the selected OS floor")


def targets():
    standard = json.loads((ROOT / "profiles.json").read_text())
    return {"xp-x86": standard["xp-x86"],
            "xp-x64": dict(standard["win7-x64"], subsystem="5.02", winver="0x0502"),
            "win7-x64-mingw13": dict(standard["win7-x64"], h5_wide=True)}
