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

Select one profile with --target xp-x86, --target xp-x64 or
--target win7-x64-mingw13. The installed kits are under
/output/h5-libs/TARGET. Each includes its manifest, response file and MIT
notice. The historical output folder and metadata names are retained for
existing Longreach Qt recipes. tools/h5_compact.py OUTPUT remains a
compatible entry point.

See [integration](docs/integration.md), [reproduction](docs/reproduction.md)
and [development](CONTRIBUTING.md). The OS versions above are compatibility
targets. Successful linking and matching libraries alone cannot qualify
an arbitrary application or plugin on those systems.

The [candidate verification record](docs/verification.md) lists the accepted
package digests, independent build comparison and positive host checks.
