# Reproducing accepted packages

See docs/verification.md for the scope of each run. tests/reference.json
records every installed file and the three package manifest digests. Source and include paths are recorded
in the manifests. For an exact comparison use Linux x86-64 with LLVM
21.1.8 and source mounted at /project. Set LLVM_BIN=/opt/llvm-21/bin when
using that compiler layout. No network is needed for the build.
The build and the standard verification, link and packaging steps use
no MinGW SDK. The compiler disables standard include directories with
-nostdinc. The functional executables link with /nodefaultlib and their
own entry points. The existing-toolchain checks below are optional.

    python3 -B tools/build.py --output /output
    python3 -B tools/verify.py /output

The accepted build uses Clang built from the 21.1.8 source release.
For the [upstream Linux x64 binary archive](https://github.com/llvm/llvm-project/releases/download/llvmorg-21.1.8/LLVM-21.1.8-Linux-X64.tar.xz)
with SHA-256 `b3b7f2801d15d50736acea3c73982994d025b01c2f035b91ae3b49d1b575732b`,
also export `LR_LLVM_RELEASE_METADATA=1` before building both sets of
libraries. This option requires the exact Clang banner from LLVM commit
`2078da43e25a4623cab2d0d60decddf709aaea28`. Leave it unset for the
source release toolchain.

The upstream binary adds its Git suffix to the CodeView producer string
even without debug info. The option records the full banner in the build
log and uses the short release name in the manifest and S_COMPILE3.
tools/codeview.py checks the precise unrelocated metadata layout and
adjusts its size, section checksum and subsequent file offsets before
archiving. Code and data bytes stay intact. All original object and
archive hash requirements still apply.

The verifier compares the installed file sets and hashes, including four
project archives and two system import libraries per target. The manifest
separates object sources, extra flags, host stack references and generated
OS imports. Build proof DLLs and maps stay outside the installed kits.
The proof checks required native owners and target PE versions.

Keep cflags for freestanding C clients. implementation_flags records the
C++23 implementation flags. Apply the per-object extra_flags as well for
the core packages. The optional provider includes all of its implementation
flags in its own manifest. Each unit uses -nostdinc, -fno-exceptions and
-fno-rtti. Global constructors and exit-time destructors are compile
errors. ABI checks reject initializer and compiler TLS sections.

tests/abi.json is independent of the output hashes. For each profile it
pins the original sorted external definitions and system references from
the C11 manifest at ef587f5. The digest covers UTF-8 names separated by LF
without a final newline. The host stack probe is a separate field. Do not
refresh these values for a source-only migration. A required addition
is listed by exact name and owning object in additional_definitions.
The verifier requires it in both views before checking the original
digests on the remaining symbols. All profiles provide direct and
imported getwc and putwc. MinGW 13 alone requires three additional
status import slots. The additional_references entries pin added
references by consuming object and symbol. additional_system_references
also requires AreFileApisANSI, GetOEMCP, PeekNamedPipe and iswctype in
the system import set. Only descriptor.obj requires PeekNamedPipe.
Each additional consumer of a symbol is checked separately. The internal
lr_tell_locked definition belongs to seek.obj. It has no installed declaration.
After these additions are accounted for, the original system imports
and the host stack probe still have to match exactly.

The per-member digests also cover the original C11 object assignments.
For each core kit, sort the output lines of llvm-nm -g -A -j with
--defined-only or --undefined-only on the bare object filenames. Keep
the filename prefix. Use the same LF framing as above. Separately, the
static definition check examines both raw COFF names and demangled
function names, including local C++ helpers.

The package source includes only original MIT code and the host audit
tools identified in provenance.json. The Python interpreter and LLVM
toolchain have their own licensing obligations. Neither their runtime
libraries nor foreign object files enter the target CRT archives.

Application qualification belongs to consumers. Check actual maps,
imports, startup and TLS, locale behavior, large files and target OS runs.
Results from an earlier application binary do not qualify a replacement.

## Optional wide length provider

    python3 -B tools/wcsnlen.py --output /output
    python3 -B tools/verify.py /output --wcsnlen

Each optional package is under /output/wcsnlen/TARGET. Link its
longreach-h5-wcsnlen.lib before @link.rsp and keep exactly one provider.
The optional archive and wcsnlen.json have separate reference digests.
Verification covers the target, ABI and implementation flags as well as
the provider and file hashes.

## Positive consumer checks

Build all three core kits and all three optional wcsnlen archives before
running this full set. Use a fresh output directory for each build.

    python3 -B tools/check.py /output

This links ten small EXEs per target against installed headers and
archives. The directory program also links one internal test object for
Win32 error translation. It checks codes 53, 67 and 161 offline.
The seek test uses the internal view to model a lost position counter
with buffered input. This state injection requires source headers and
does not add an installed API. Other failed end seeks exercise ungetc
with a different byte and a stream at EOF. Check the indicator before
the next read and verify the tracked position separately.
The pipe test compares all four descriptor layouts with system _fstat64
on three unread bytes, two remaining bytes, an empty pipe and a closed
writer. The scan test checks %n with incomplete and bounded decimal
exponents and independently verifies the _strtod_l end pointer.
The C caller also compares the initial 256 byte classifications,
mixed integer and floating-point scan destinations, and bounded numeric
fields with inline and allocated storage. The checks cover system allocation pairs, locale input, calendar
and TLS cleanup, binary wide lines, failed seeks, native locale snapshots,
the 152-byte lconv adapter, native append/text/pipe behavior and sparse
binary positions above 2 and 4 GiB. Separate test import libraries and the
test stack helper never enter an installed kit. C and C++ compile-only
probes check all four retained _l collate declarations, _sscanf_l and
_iswctype_l, plus the direct _wcreate_locale declaration in both modes.
wide_ctype.exe checks direct and imported generic classification
against the existing predicates and the native C classification,
including WEOF, Latin-1, Cyrillic and U+3000. It retains an explicit C
handle while switching native LC_CTYPE to Russian and back, checking
the mask and both case conversions. The seek_failure test injects a lost
binary counter after read-ahead and at 5 GiB plus 17 bytes. It checks
position queries, cookie preservation and a wide line containing 0xffff
after successful fseek and fsetpos. The large-file probe also places
five output bytes into a 512-byte buffer at offset LONG_MAX - 1,
loses the counter and requires -1/ERANGE without changing the cookie
or descriptor position. It checks a file explicitly dated in 2040,
projects time32 fields and rejects enumeration duplicates or a final
errno other than ENOENT. It also injects the lost counter
immediately before fputws, fgetws and fgetwc. Check the three UTF-16
units, EOF and error indicators, the cursor across fflush and the next
unread character. The last read at EOF must still report EOF.

Without an SDK, stdio_lines.exe checks getc, putc, fread and fwrite
with real bytes and a position check after each call. tools/check.py
inspects those four routes plus wcrtomb_s, localeconv and _iswctype_l
in the stdio_lines, native_locale and wide_ctype link maps. The block
I/O slots are checked alongside their functions, as is the Win7
localeconv adapter. tests/test_providers.py rejects changed, missing
and duplicate entries. The check verifies
both the LR import slots and their backing functions.

The standalone owner header is compiled in C and C++. The scan probe
covers descending ranges, a CP932 trail byte equal to the closing
delimiter, UTF-8 supplementary characters and the private wide input
path. It distinguishes malformed input from a delimiter and a width
limit. The search test switches to OEM file mode in its own process
and looks up a file created via its wide name. It also checks the GNU
x86 aliases, all eight timestamp and size layouts, lossless wide
names and an explicit code page that
differs from the system ANSI page. On 1251/866 and 1252/437 it creates
two names corresponding to byte 0x80 and checks search and status sizes
against an independent wide open. Native fopen and _open must agree
on the literal and on the returned bytes. The program reports which
file the native CRT selected in OEM mode. The CI parser requires
exactly one such observation before the success message. Hosts with
other page pairs omit this fixture and cannot qualify it in CI.
The fixture writes distinct timestamps with narrow _utime64, checks
_stat64 and verifies both wide paths after each operation. It repeats
the OEM update with the LR code page explicitly set to the ANSI page.
A separate single-name test of an explicit page runs on all hosts.
For real files at the time32 ceiling and in 2040 the program compares
narrow, wide and descriptor status in three layouts. A synthetic record
tests individual date fields and the independent signed size limit.
The same program compares native and adapted status for a file held
without sharing, after close, and for wildcard patterns. It imports the
system _findfirst64, _stat64 and _wstat64 as independent controls.
The calendar and locale program checks UTC with and without an offset,
the Unix epoch west of UTC, leap day, both 2024 US clock changes,
local and UTC conversion, time strings, integer parsing, case mapping
and collation order against transformed keys. It checks both sides of
the time32 conversion ceiling in UTC and PST8. It changes TZ only in
its own process.

The scan probe checks the GNU long double layout and the ten significant
x87 bytes for 1 + 2^-60. The large-file probe compares sizes, modes and
timestamps across narrow paths, wide paths and file descriptors. It tests
all four layouts through 2 GiB minus one byte, the 64i32 overflow path
at 2 GiB and above, and both 64-bit size layouts through 5 GiB + 5.
The wide-line probe compares native-mode results, file position, flags
and contents with direct calls into msvcrt.dll. Its separate tracked
binary checks require the full 0xffff round trip.

The linker output is checked for its target PE version, actual DLLs and
import names, AMD64 entrypoint unwind records and ABI tags. The package
proof additionally requires unwind for the non-leaf memmove_s function.
Hashes, imports, maps and PE/unwind records accompany the functional EXEs.

On a compatible Windows host run every EXE from /output/positive/TARGET.
Each must print its success line and return zero. file_modes.exe creates
lr-file-modes.dat with CREATE_NEW, and binary_large.exe creates
lr-binary-large.dat with CREATE_NEW and requires sparse-file support.
find_time.exe creates lr-ts-, lr-mode- and lr-cp- fixtures, including a Unicode
file name, and requires a filesystem that preserves timestamps through
2040. It also creates a directory junction and compares narrow and wide
status before and after removing its target. The target carries a distinct
year-2000 timestamp. Use a fresh, empty directory on a local NTFS drive
that supports junctions and permits the system tmpfile to create its
temporary file. The large-file test reopens the sparse seed without truncation.
Record any SKIP lines from native_locale.exe separately. Native Japanese
LC_CTYPE and LC_MONETARY support can differ, as can acceptance of UTF-8
by LC_ALL and LC_CTYPE. Unsupported categories do not count as coverage.
The mixed English/Russian and Russian/German views remain mandatory.
An unsupported native name must not silently select an LR C locale.

## Existing MinGW toolchains

Run this optional check once per profile with the corresponding target
Clang driver. Supply an existing MinGW 5 XP or MinGW 13 Windows 7
sysroot via the driver. Use a fresh kit from the same revision.
To check the minimum interpreter, run each profile with Python 3.6.
Include the MinGW 13 route because only that route queries the SDK
archive path through subprocess.check_output.

    python3 -B tools/check_mingw.py /output --target xp-x86 \
        --driver /path/to/i686-w64-mingw32-clang

For xp-x64 and win7-x64-mingw13 use the matching x86_64 driver.
The check compiles C and C++ with actual host declarations, verifies
the file and locale tags and links without default libraries. Require
GNU x87 long double with 64 bits of precision, maximum exponent 16384
and storage of 12 bytes on i686 or 16 bytes on AMD64.

The optional C++23 codecvt and wofstream probe requires a matching
external C++ runtime. Add --cxx-driver /path/to/target-clang++ and
--save-clients /clients. It produces codecvt.exe, codecvt.map, codecvt.trace and
codecvt-inputs.json beside
the C and C++ joint clients. Link through the copied kit response file.
The LLD reproduction archive is read without extracting paths. Every
input archive whose name belongs to the kit must match its recorded
SHA256, including archives automatically added by the external driver.
The saved JSON records those paths and hashes. Native CP1251 must produce C0 for U+0410.
Available CP932 must produce 93 FA for U+65E5. Test codecvt::out and
the complete file after wofstream::close, retain an explicit C handle
and set LR ambient CTYPE to the opposite encoding. Require both the
native selection and LR ambient selection to survive these operations.
Record an unavailable Japanese selection as a skip. The client can
retain USER32 and PSAPI diagnostics from its external XP runtime.
Those OS imports are permitted for this client only. Its C++ runtime,
SDK headers and startup never enter the CRT kit.

Check 41 references per language and target. The original 34 cover search, plain
stat/fstat, position and cookie calls, locale control and calendar calls.
The isolated link map must assign 30 names on MinGW 5 and 33 on MinGW 13
to Longreach archives. A second link uses the normal SDK driver for
the remaining names. On XP verify msvcrt.dll imports for difftime,
gmtime, localtime and mktime. On Windows 7 verify the MinGW stat64
wrapper in the GNU LLD map. This second check requires the corresponding
SDK libraries and startup.

A third link combines both objects with a runtime probe, the kit and
normal SDK startup. If the driver injects a kit by default, point that
path at the same candidate for the entire check. Inspect the joint COFF
map for the same LR providers, including stdio_cookie.obj for fgetpos
and fsetpos. On XP the four calendar functions must still come from
msvcrt.dll. On Windows 7 verify that the MinGW wrapper references
_stat64 directly and the joint image resolves it to narrow_status.obj.
Only kernel32.dll and msvcrt.dll may appear in its import table.

The seven additional references must be present in runtime.obj and
resolve to the expected providers in the joint map. getc and putc use
stdio_char.obj, fread and fwrite use stdio_iat.obj. The wcrtomb_s and
_iswctype_l import slots lead to wcrtomb.obj and ctype.obj. XP uses
system localeconv. The 152-byte layout uses h5_lconv.obj. Of these
seven names only fread, fwrite and localeconv appear in the system
imports. An adapter can itself call the native function.

The script does not execute target code. Add --save-clients /clients
to retain joint-c.exe, joint-cxx.exe and their maps under /clients/TARGET.
Use a fresh destination. Run each EXE on Windows in an empty writable
directory. Require exit zero and "Longreach CRT GNU joint client OK".
Both languages check fpos_t against long long for type, eight-byte size
and alignment. Each program seeks to 5 GiB plus 17, saves the cookie,
seeks back to zero and restores the offset. It also checks stat on the
empty file and both signs of difftime against epoch zero. A separate
three-byte file exercises single-byte and block I/O. Verify offsets
1 and 3 in each direction and the final length. Require a Russian
decimal comma (including the wide field for the 152-byte layout),
explicit C locale classification and CP1251 conversion of U+0410 to C0.
When Japanese LC_CTYPE is available require U+65E5 to produce 93 FA.
Otherwise record "SKIP native Japanese LC_CTYPE unavailable".

The active GNU headers did not declare _wcreate_locale on any profile.
Check its direct LR declaration separately and do not infer an IAT
requirement. The driver and its headers remain external.
The ordinary GitHub build uses
freestanding headers and does not include these SDKs.

## Continuous integration

The [workflow](https://github.com/OpenKaryon/longreach-crt/actions/workflows/source-checks.yml)
runs on pushes to main, pull requests and manual dispatch. The source job
checks Python syntax, MIT declarations, incorporated tool hashes and
relocated include flags. Linux verifies the pinned LLVM download, extracts
a clean Git tree at /project and builds all three profiles. A manifest,
ABI, PE or reference mismatch stops the build. Investigate differences
before updating a reference. Keep the compiler version, path and source
line endings identical when comparing builds.

The build job stages installed files, Windows probes and probe manifests
in a one-day CI input artifact. Two Windows Server jobs independently
verify the target, subsystem and executable hash before running a program
in a fresh directory. Each requires a zero exit and the expected output.
Only native_locale.exe may report a SKIP. Each of the four declared
native locale reasons is accepted at most once per invocation. Unknown
or repeated reasons fail the job, as does a missing success line.
The security job checks invalid parameters, an ACL-protected file, worker
isolation, cleanup and concurrent FILE locking. It runs only in GitHub
Actions. A hosted Windows result cannot establish an XP or Windows 7
application result. See the historical runs in [verification.md](verification.md).

## Recreate the downloadable ZIP files

Start with both sets of packages built above from the same clean Git
revision. Supply the full source SHA from that checkout. If /project is
an exported tree, obtain the SHA from the original checkout before export.
Use a new destination outside the kit tree.

    python3 -B tools/bundle.py --output /output --dest /dist --revision "$(git rev-parse HEAD)"
    cd /dist
    sha256sum --check SHA256SUMS

The package job runs after both Windows suites pass. It checks every
reference hash again, packages twice, compares both directories and
verifies the outer checksums. Only main produces a downloadable distribution.
The artifact name contains the full commit. Each inner ZIP name contains
the target and first 12 hex digits. SOURCE.txt identifies the full commit.
The ZIP contains the installed kit at its root, the optional archive and
its manifest and license under wcsnlen/, integration documents and a
SHA256SUMS list covering every other member. Fixed timestamps, file modes,
ordering and uncompressed bytes keep the inner ZIPs reproducible. The
outer Actions transport archive can vary. The checksums establish byte
equality with the listed files. Verify the originating repository, commit
and successful run independently.

The distribution excludes test executables, link maps, logs, proof DLLs
and compiler tools. No step creates a tag or GitHub Release.
