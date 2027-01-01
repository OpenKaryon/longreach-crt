# Longreach CRT

[![Longreach CRT CI](https://github.com/OpenKaryon/longreach-crt/actions/workflows/source-checks.yml/badge.svg?branch=main)](https://github.com/OpenKaryon/longreach-crt/actions/workflows/source-checks.yml?query=branch%3Amain)

A compact MIT-licensed compatibility layer over the operating system's
msvcrt.dll, built on Linux with LLVM, Clang and LLD. All implementation
units, including the optional wcsnlen provider, use freestanding C++23.
Applications keep the C ABI. They can still use a C compiler and linker.
No target C++ standard library, exceptions or RTTI are required.

Building, verifying, testing and packaging the kits requires no MinGW
SDK or Windows SDK. The target names identify consumer ABI layouts.
[Optional external client checks](docs/reproduction.md#existing-mingw-toolchains)
use an existing consumer toolchain to verify its headers and startup.
Those inputs never enter the kits.

| Target | Minimum OS | time_t | off_t | lconv bytes |
| --- | --- | ---: | ---: | ---: |
| xp-x86 | Windows XP SP3 | 32 | 64 | 48 |
| xp-x64 | Windows XP x64 SP2 | 64 | 64 | 88 |
| win7-x64-mingw13 | Windows 7 SP1 | 64 | 64 | 152 |

The host provides startup, compiler support and thread management. The OS
provides allocation and formatted output. Longreach CRT supplies missing
ABI, locale, calendar and file compatibility, including FILE locks,
64-bit positioning and the _sscanf_l input adapter needed by libc++.
Keep the system DLL installed by Windows. No Microsoft DLL, static CRT,
SDK or target sysroot is included in these packages.

## Download a checked build

Open a successful [main workflow run](https://github.com/OpenKaryon/longreach-crt/actions/workflows/source-checks.yml?query=branch%3Amain)
and match its full commit to the revision you need. Download the
`longreach-crt-<full SHA>` artifact. Extract the outer ZIP and check
`sha256sum -c SHA256SUMS` before selecting one profile. Extract its ZIP into
a fresh directory. Check the inner `SHA256SUMS` there and read `SOURCE.txt`.
The [integration guide](docs/integration.md) covers archive order, ownership
and ABI constraints. Keep the optional `wcsnlen/` provider separate.

Actions retains these development builds for up to 30 days. The temporary
`ci-inputs-*` artifact is for the Windows test jobs. See the
[workflow and packaging notes](docs/reproduction.md#continuous-integration)
for coverage and how to reproduce a download.

## Build

Use Linux x86-64, Python 3.6 or newer and LLVM 21.1.8. Mount the source at
/project for comparison with the accepted package hashes. Set LLVM_BIN
to the directory containing Clang, LLD and the LLVM COFF and archive tools.

    cd /project
    export LLVM_BIN=/opt/llvm-21/bin
    python3 -B tools/build.py --output /output
    python3 -B tools/wcsnlen.py --output /output
    python3 -B tools/verify.py /output --wcsnlen
    python3 -B tools/check.py /output

This sequence builds and verifies the kits, then links and inspects ten
functional Windows EXEs per target. The optional wcsnlen provider is
built separately because the full probe set uses it. Keep its archive
separate when linking an application.

The check step runs on Linux and produces EXEs under /output/positive/TARGET.
Execute them on the matching Windows system using the
[positive consumer checks](docs/reproduction.md#positive-consumer-checks).
For exact package hashes, use the compiler and metadata settings in
[reproduction](docs/reproduction.md#reproducing-accepted-packages).

For a single-kit build, tools/build.py and tools/wcsnlen.py accept
--target xp-x86, --target xp-x64 or --target win7-x64-mingw13.
The complete verification and probe commands above expect all three
profiles. The installed kits are under
/output/h5-libs/TARGET. Each includes its manifest, response file and MIT
notice. The historical output folder and metadata names are retained for
existing Longreach Qt recipes. tools/h5_compact.py OUTPUT remains a
compatible entry point.

## Installed API

Compile consumers against the generated kit's include/ directory.
The source include/longreach/ directory also contains internal and
historical declarations that are outside the installed API.
Packaging installs twelve headers and takes the installed stream.h
from the source compact_stream.h. Read the
[installed header contract](docs/integration.md#installed-headers-and-package-layout)
before selecting headers or mixing providers.

## Repository layout

| Path | Purpose |
| --- | --- |
| [src/](src/) | Freestanding C++23 implementation, private headers and shared implementation fragments |
| [include/longreach/](include/longreach/) | Source headers, including the subset selected for installation |
| [imports/](imports/) | Inputs used to generate system DLL import libraries |
| [tools/](tools/) | Build, verification, inspection, optional consumer checks and packaging |
| [tests/](tests/) | Functional probes, ABI and digest references, and GitHub-only security checks |
| [scripts/audit/](scripts/audit/) | MIT-licensed host-side Git audit tools |
| [docs/](docs/) | Integration contracts, reproduction instructions and verification history |
| [profiles.json](profiles.json) | Base target records used by [tools/config.py](tools/config.py) to derive the three kit profiles |

## Documentation

- [Integration](docs/integration.md) covers installed headers, archive order,
  ownership, locale boundaries and positioning limits.
- [Reproduction](docs/reproduction.md) covers compiler settings, probes,
  optional external clients, CI and downloadable ZIPs.
- [Verification](docs/verification.md) records accepted digests and the scope
  and results of each check.
- [Review dispositions](docs/review_resolution.md) records findings and their resolution.
- [Contributing](CONTRIBUTING.md) covers changes, licensing, commits and Git hooks.
- [Security](SECURITY.md) covers sensitive reports and hosted checks.
- [Changelog](CHANGELOG.md) records changes awaiting a release.
- [Provenance](provenance.json) records incorporated files and their MIT notices.
- [License](LICENSE) supplies the project's MIT terms.

The OS versions above are compatibility targets. Successful linking and
matching libraries alone cannot qualify an arbitrary application or plugin
on those systems.
