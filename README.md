# Longreach CRT

A compact MIT-licensed compatibility layer over the operating system's
msvcrt.dll, built on Linux with LLVM, Clang and LLD. All implementation
units, including the optional wcsnlen provider, use freestanding C++23.
Applications keep the C ABI. They can still use a C compiler and linker.
No target C++ standard library, exceptions or RTTI are required.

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
