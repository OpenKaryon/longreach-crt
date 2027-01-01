# Candidate verification

Each section records a specific source revision and check scope. Use the
revision and package digests together when selecting a result. A recorded
probe run qualifies the cases and operating systems listed in that section.

## Contents

- [Follow-up review of 823469a](#follow-up-review-of-823469a)
- [Follow-up to c671671](#follow-up-to-c671671)
- [Follow-up to 751f371](#follow-up-to-751f371)
- [Follow-up to 26fac1c](#follow-up-to-26fac1c)
- [Follow-up to db7b864](#follow-up-to-db7b864)
- [Follow-up to 6cb1f1c](#follow-up-to-6cb1f1c)
- [Follow-up to 64ffe3c](#follow-up-to-64ffe3c)
- [Follow-up to cb5a891](#follow-up-to-cb5a891)
- [Compatibility fixes following 2803907](#compatibility-fixes-following-2803907)
- [Freestanding C++23 review follow-up through 2803907](#freestanding-c23-review-follow-up-through-2803907)
- [Before the review fixes at ce716d2](#before-the-review-fixes-at-ce716d2)
- [C11 epoch, implicit conversion and enumeration at ef587f5](#c11-epoch-implicit-conversion-and-enumeration-at-ef587f5)
- [Native boundary correction at 93bb92d](#native-boundary-correction-at-93bb92d)
- [Initial publication baseline](#initial-publication-baseline)
- [Consumer entry points](#consumer-entry-points)

## Follow-up review of 823469a

Two independent static reviewers found no confirmed runtime blocker.
Both identified the need to bind the optional C++ link to the supplied
kit and extend the lifetime of the test FILE buffer. The corrected
probe passes the copied link.rsp, verifies all kit-named archives from
the LLD reproduction inputs against the manifest and saves the digests.
The buffer now belongs to the caller until native_close on every path.
It is not changed again after I/O begins.

The C++ probe also repeats each conversion with native LC_CTYPE set to
C while the facet uses Russian or Japanese. It checks native selection
after codecvt::out and after close, LR ambient selection and explicit
C classification. This distinguishes restoration from a coincidentally
correct starting locale. The modified probes were rerun on Windows 11
and the three guest profiles. Unavailable Japanese on XP remains a skip.

Two additional static questions remain outside these six dispositions.
A legacy series of failed-position assertions does not clear errno
between every call. The new buffered-limit test clears errno separately.
Empty-path _doserrno behavior requires an independent native comparison.
Neither question establishes a new runtime defect in the current pass.

## Follow-up to c671671

Linux LLVM 21.1.8 and Python 3.6.8 rebuilt a clean export of 35cc156
without a target SDK. The 63 core files, three optional wcsnlen packages
and 30 functional programs matched the tested build. Relative to
c671671, only seek.obj in longreach-consumer.lib changed. Public headers,
definitions, system imports, link order, ABI and other library members
are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 349 | 3f61032a6efed68a6beb2ec24d5166c7c082fb070d59a6fefc9deb80cb333b8c |
| xp-x64 | 56 | 336 | fb3155dd41edc1beb487166c60055f4326d7f4629b70ebf01919d05690f24b51 |
| win7-x64-mingw13 | 57 | 341 | c9264acf218854b611fa9bae48475bec664f531ee1235c05a1e6d2ce628cd31c |

| System | Functional programs | External clients | Unavailable native selections |
| --- | ---: | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | 3/3 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | 3/3 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | 3/3 | UTF-8 LC_ALL |
| Windows 11, all three profiles | 30/30 | 9/9 | UTF-8 LC_ALL on each profile |

The additional external client uses a C++ standard library to exercise
codecvt::out and wofstream. CP1251 disk bytes matched C0 C0 after close.
Available CP932 matched 93 FA 93 FA. The test retains an explicit C
handle and an opposing LR ambient encoding, then verifies native and
ambient selections. CP932 on XP is excluded from coverage.

The map-check control replaced the owners of the fread and fwrite
import slots on all profiles and the direct localeconv function on
Win7. The baseline accepted all seven changes. The fixed checker
rejects them. The real map providers remained correct.

The enumeration control supplies valid records followed by EIO or a
duplicate. The baseline accepts them. The strengthened check rejects
both, while the actual large-file enumeration completes normally.
Setting the file date to 2040 makes the baseline status expectation
fail with code 54. Correct independent time32 projection passes.

Five buffered output bytes at physical offset 2147483646 produce native
ftell -2147483645. With a lost counter the baseline returns that value.
The fixed path returns -1/ERANGE and leaves fgetpos output untouched.
The functional regression checks both the cookie and physical offset.

The Git hook installer is host-side. Python 3.6.8 fails on future
annotations. Python 3.11.2 successfully installs the three hooks in a
temporary repository in each consumer environment. This is separate
from the target Windows ABI and from the kit build interpreter.

All executed guest inputs were read back and matched by SHA256.
The existing Windows output parser and installed-flag tests pass.
The map-check regression passes on Python 3.6 and the host interpreter.
These are local results. No GitHub security suites, Qt builds or
release qualification were run in this pass.

## Follow-up to 751f371

A clean export of 6e7dd9b built on Linux with Python 3.6.8 and LLVM
21.1.8 without a target SDK. The 63 core files, three optional wcsnlen
packages and 30 functional programs matched the tested build byte for
byte. Only stdio_wchar.obj in longreach-stdio-iat.lib changed relative
to 751f371. External definitions, system references, link order, ABI
tags and installed headers are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 349 | `5063257bb3bc82a19db4a59903450b0a35d4b3f8bf61d7b3bb2c55f8fee6ab93` |
| xp-x64 | 56 | 336 | `359c536a5d31555734ccc255b703d6b9371effc31b02088b11cbb855d0101816` |
| win7-x64-mingw13 | 57 | 341 | `ca6568b82db321c56e3280dd26878f6cba7313d7814ff695e8bc8fcdb3e8902d` |

| System | Functional programs | External C and C++ clients | Unavailable native selections |
| --- | ---: | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | 2/2 | UTF-8 LC_ALL |
| Windows 11, all three profiles | 30/30 | 6/6 | UTF-8 LC_ALL on each profile |

Each guest returned matching executable digests. The same three cases
ran on each target and on Windows 11.

1. With the counter set to -1 just before I/O, the baseline wrote only
   A and 0xffff, returned failure and left four bytes. Reading a fresh
   A, 0xffff, B, Z returned only A. Both the line and single-unit probes
   lost pending input on flush and jumped to byte eight. After the fix,
   all six bytes round trip. Flushing after the line preserves offset six
   and the next Z. Flushing after the single 0xffff preserves offset four
   and the next B. The test models the state after loss of position.
   It does not reproduce an underlying disk failure.
2. On both revisions, C and C++ clients read and wrote ABC with positions
   one and three in each direction. The separate large-offset test kept
   its file empty. All four byte I/O functions resolved to LR.
3. Both revisions passed explicit wide classification, CP1251 conversion
   and decimal comma checks with the expected providers. The 152-byte
   adapter also returned the wide comma. CP932 ran on Windows 7 and 11.
   Unavailable selections on XP are excluded from coverage.

The optional client check inspected 41 references per language and
profile, 246 total. Its consumer SDKs supply their own headers and
startup. The standard probes independently checked the seven additional
providers without those SDKs. These local runs exclude Qt builds and
the GitHub-only security suite.

## Follow-up to 26fac1c

Linux LLVM 21.1.8 rebuilt a clean export of 0feebfe. The working build
and clean export matched byte for byte across 63 core files, three
optional wcsnlen packages and 30 functional executables. Compared with
26fac1c the changed libraries are longreach-consumer.lib and
os-kernel32.lib. The changed implementation objects are decimal.obj,
number.obj, descriptor.obj and pathstat.obj. The only additional system
reference is PeekNamedPipe from descriptor.obj. The external definitions,
ABI tags, headers, link order and stack probes are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 349 | `cfd66d84d3fc797119f5cffed2f8ef7b01c0a85798842d4348a60f55477b7421` |
| xp-x64 | 56 | 336 | `a411119aa533d85f3b41f9760959559de047edcca07fbd28be5ce124281ea748` |
| win7-x64-mingw13 | 57 | 341 | `a0d70e57a1e209f4ee2a2697d6d5b98496f6a4d9e7ae1053b9a9418c544a6b42` |

| System | Functional programs | SDK clients | Unavailable native selections |
| --- | ---: | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | 2/2 | UTF-8 LC_ALL |
| Windows 11, all three profiles | 30/30 | 6/6 | UTF-8 LC_ALL on each profile |

The executables copied back from each guest matched the input digests.
Each returned zero and printed the expected output. Unavailable native
locale selections are excluded from coverage. These are local results.
They do not qualify a Qt rebuild or a GitHub Actions run.

Separate probes compared 26fac1c and the revised code against system
msvcrt.dll on the three target systems.

- Read a from abcdef and push back X. After a negative SEEK_END beyond
  the start, system fseek lost X and reported offset six. The LR tracked
  stream lost X and restored offset zero, where it read a. A separate
  failed seek at EOF cleared the indicator on both paths. LR keeps its
  stronger position rollback without promising buffer restoration.
- With three bytes in a pipe, after reading one, after draining it and
  after closing the writer, the system returned sizes 3, 2, 0 and 0.
  LR previously always returned zero. All four layouts now match.
- Both scanners converted 1e+ to 1. LR now consumes three bytes instead
  of one, including when a width of three cuts off the final digit of
  1e+2. The complete input still converts to 100. GNU hexadecimal input
  remains an extension. The system scanner stopped after the initial
  zero in 0x1p+2 while LR consumed the full field and assigned 4.
- The minimum Python 3.6.15 interpreter ran both XP SDK checks. The
  MinGW 13 query raised TypeError for the text argument before the fix.
  With universal_newlines, Python 3.6.15 and 3.11.2 produced identical
  provider lists and identical C and C++ clients for all three profiles.
- Directory junctions had a target timestamp of 2000-01-01 UTC. LR
  previously returned that timestamp and then ENOENT on target removal.
  Both path widths now retain the junction's own timestamp. A separate
  Windows 7 symbolic link to a six-byte file now reports size zero and
  stays queryable after target removal, matching the native controls.
  The XP controls used junctions. The Windows 11 host did not grant
  symbolic link creation. These results concern entry identity only.
  Host-specific system CRT time zone adjustments can still differ.

On Windows 11, linking the expanded tests against 26fac1c reproduced
the decimal, pipe and junction failures on each ABI with exit codes 18,
43 and 152 respectively. The failed-seek state test passed on both
revisions.

## Follow-up to db7b864

[0eb90c0](https://github.com/OpenKaryon/longreach-crt/commit/0eb90c0f83c5311f432f7fa9366ed94115a5b702)
was rebuilt from a clean Git export with Linux LLVM 21.1.8. All 63 core
files, three optional wcsnlen packages and 30 functional programs matched
the working build byte for byte. Only longreach-consumer.lib and
longreach-stdio-iat.lib changed relative to db7b864. The external
definitions, system references, link order and installed headers stayed
the same.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 349 | `2a20d07e5112667b10be493519abc9c31deed167ead154ef012f7c0fd4716127` |
| xp-x64 | 56 | 336 | `8da784939363b5646537323fa47a890cda93248a9af6a9e8f73d35916f9c7510` |
| win7-x64-mingw13 | 57 | 341 | `b7095e4e50d7ae4ca2786cbecb4a85d1f430315e763797ff8c0b42aef9c52baf` |

[GitHub Actions](https://github.com/OpenKaryon/longreach-crt/actions/runs/53058520194)
passed 30 functional and three security programs on Windows Server 2022.
The three ZIP files and SHA256SUMS matched local packaging byte for byte.
All three functional runs reported native ANSI selection in OEM mode.
The same input selected the OEM file on the three older Windows systems
and Windows 11. Use wide paths when file identity must survive that
difference.

With the candidate kit selected throughout each SDK, the six C and C++
links checked 34 references each. The XP drivers retained system difftime,
gmtime, localtime and mktime. In the Windows 7 profile the MinGW 13 stat64 wrapper
resolved _stat64 to longreach-consumer:narrow_status.obj. The two Win7
clients had no _stat64 import. All six used stdio_cookie.obj for fgetpos and
fsetpos with the SDK's eight-byte fpos_t. Each saved and restored the
offset 5368709137 in a tracked binary file.

| System | Functional programs | SDK clients | Unavailable native selections |
| --- | ---: | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | 2/2 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 11, all three profiles | 30/30 | 6/6 | UTF-8 LC_ALL on each profile |
| Windows Server 2022, all three profiles | 30/30 | Outside CI | UTF-8 LC_ALL on each profile |

Copied-back XP executables matched their local SHA-256 values. The native
Windows 7 SP1 AMD64 control on build 7601 covered db7b864. For that
profile the revised results in this table cover Windows 11 and Server
2022. Native locale skips do not count as coverage.

The following controls compare db7b864 and the revised code.

- An injected loss of the binary position after reading `a` led to a
  repeated `b` or premature EOF after reading `b` and flushing. Both cases
  now resume at byte offset two with `c`. Ordinary loss remains unproven.
- The time32 status forms previously returned ERANGE for a file dated
  2040. Narrow, wide and descriptor calls now retain the record and
  report -1 for that date. Full time64 values remain exact. At the first
  second above 2147483647, native XP x86 returned -2147483648. LR uses
  -1 consistently. These checks cover the LR date boundary, without
  assuming that all system CRTs apply identical time zone corrections.
- Timestamp updates through the same narrow byte spelling selected the
  expected wide file in both process modes. An explicit LR ANSI page
  selected the ANSI file even in OEM mode. The other file kept its date.

These are CRT and SDK client checks. They do not qualify a Qt rebuild.

## Follow-up to 6cb1f1c

Linux LLVM 21.1.8 rebuilt a clean Git export of aef1f31. All 63 core
files, three optional wcsnlen packages and 30 functional programs matched
the working build byte for byte. Relative to 6cb1f1c the changed libraries
are longreach-consumer.lib, longreach-stdio-iat.lib and os-kernel32.lib.
GetOEMCP is the only new system import. The one additional definition,
lr_tell_locked, is an internal cross-object helper. Installed headers,
ABI tags, link order, stack probes and optional providers are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 349 | `6f4a3b94f31bd0c62a3adfbdc79016720060f86f87b5e10042225f05f982f8be` |
| xp-x64 | 56 | 336 | `133047a239f23e69c40b0b0d975b53491bf8377c8708a8baf178ec66f963b3a0` |
| win7-x64-mingw13 | 57 | 341 | `ae24b1a2cbbaaaf84ebec8cf31f79dddbcd9f11e64457993b8ada335e093a08f` |

Guest executables were copied back and compared with the clean build.
Each program returned zero and produced the required output. Unavailable
native locale selections are excluded from coverage.

| System | Programs | Unavailable native selections |
| --- | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | UTF-8 LC_ALL |
| Windows 11, all three profiles | 30/30 | UTF-8 LC_ALL on each profile |

Separate before and after probes on each target and on Windows 11 gave
the following results.

- After read-ahead, the probe marked a tracked binary position unknown.
  Previously fseek and fsetpos returned success but the next wide line
  containing A, U+FFFF and B stopped at byte four. Both now restore the
  counter and reach byte six, matching _fseeki64. With an unknown counter
  at 5 GiB plus 17, ftell and fgetpos now agree with _ftelli64 on ERANGE.
  The output cookie remains unchanged. This test injects the state.
- With LR C selected, the narrow byte 0x80 denoted two distinct files
  on 1251/866 and 1252/437. Previously OEM search and status identified
  the two-byte ANSI file but native fopen and _open read the one-byte
  OEM file. All four now agree on the one-byte file in OEM mode and
  the two-byte file in ANSI mode. This supersedes the older default
  page result below. Explicit LR pages still remain fixed.
- The held three-byte file allowed metadata access before and after
  close in all four narrow and wide status calls. For star and question
  mark patterns the old errno/DOS pair 22/123 became 2/2, matching
  system status. A separate Windows 11 control with a less-than sign
  could select another existing file in native status. LR rejects that
  spelling even when a potential wildcard match exists.
- For U+0085, U+00E9, U+0410, U+0430 and U+3000 the explicit C masks
  and case conversions remained stable across the change to native
  Russian LC_CTYPE. The native Cyrillic case conversion changed.

Six real GNU C and C++ client builds checked 204 references in total.
Each XP client resolved 30 through the kit and four through msvcrt.dll.
Each Windows 7 client resolved 33 through the kit and stat64 through
MinGW. These are compile and link checks. Full consumer execution,
GitHub-only tests and new SDK qualification are separate.

## Follow-up to 64ffe3c

A clean Git export of f9421c8 built with Linux LLVM 21.1.8 at /project
matched the working build byte for byte for all 63 core files, the three
optional packages and all 30 functional executables. Compared with
64ffe3c, the changed archives are longreach-consumer.lib, os-kernel32.lib
and os-msvcrt.lib on each profile. The changed core members are find,
ctype, scan and seek. AreFileApisANSI and iswctype are the two additional
system imports. All external definitions, installed headers, ABI tags,
startup requirements, link order and optional providers are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 348 | `8d9bb7c49f52fe022ba1cf624f59d8210e287c5818efb65ea4bfae9f7d252852` |
| xp-x64 | 56 | 335 | `f868b35c00129cb411dcc44d5eba4031458cd1b2b40fe8f3f4c8e3328fea6cd9` |
| win7-x64-mingw13 | 57 | 340 | `4f37258670304cb2df104b1a1a048870155f2009f5e2e145b6e3bd26d38cea03` |

All six C and C++ clients with MinGW 5 or 13 headers passed the x87
layout checks. The linker maps attributed all 16 references per client
to Longreach archives. These checks cover the tested driver settings.
A new consumer build still needs its own startup, import and runtime tests.

### Functional results for f9421c8

Every executable returned zero and printed its required success line.
Guest executable hashes were checked by copying the files back and
comparing them with the clean build. Optional native locale selections
are excluded from coverage when unavailable.

| System | Programs | Unavailable native selections |
| --- | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | UTF-8 LC_ALL |
| Windows 11, all three profiles | 30/30 | UTF-8 LC_ALL on each profile |

Separate before and after probes on the three guests reproduced the
OEM issue with two files of different lengths. ANSI/OEM page pairs were
1251/866 on XP x86 and Windows 7, and 1252/437 on XP x64. The exact
pattern byte 0x80 originally found a one-byte file in OEM mode even
though the same input to stat selected the two-byte file. After the fix,
both modes selected the two-byte file and sizes matched for every
enumerated name in this fixture.

The native narrow CP932 control accepted .932 on all three guests.
It stored byte 81 hex and a terminator, with two bytes consumed.
The native .65001 character locale was unavailable. The explicit LR
UTF-8 tests therefore check the declared error policy independently.
For the C wide mask, all eight comparison units matched the system
after the change, including U+0085. An ordinary failed seek preserved
position one before and after the change. With the internal counter
set to unknown, it previously returned to zero. The same test now
preserves position one and reads the second byte.

The legacy system _stat, _wstat and _fstat controls returned a signed
size of -2147483648 at 2 GiB. Longreach retains its checked 64i32
projection. The three forms return ERANGE and preserve the caller record.
These are functional results only. Hosted CI and application qualification
are separate.

## Follow-up to cb5a891

The reference packages were rebuilt from the d07f0c9 Git snapshot at
/project with Linux LLVM 21.1.8. The 63 installed files, including all
three manifests, and three optional packages matched the working build.
All 30 functional programs matched byte for byte. Of the 21 libraries
only longreach-consumer.lib and longreach-stdio-iat.lib changed for each
profile relative to cb5a891. The OS imports, stack probes, installed
headers, ABI tags and link order are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 348 | `c455d794cfc43ae4f9c663f3690cfc990f8b1e0734acb4b23aee4b77e4065728` |
| xp-x64 | 56 | 335 | `8b5188d0d229f0deed537787819f2bbc4d3e7504ade0527056fb58e3a10e768d` |
| win7-x64-mingw13 | 57 | 340 | `d2ad170edf413f34dd7a5796e291a4a87c571370516012b950aed9bf38680a04` |

Direct and imported getwc and putwc belong to stdio_wchar.obj. Only
MinGW 13 adds _stat64i32 and _fstat64i32 import slots in narrow_status.obj
and descriptor.obj. The new internal pathstat.obj reference goes to the
existing _set_doserrno. The baseline symbol checks account for each
addition by name and object. All six C and C++ clients with actual MinGW
5 or 13 headers linked and passed the provider checks for seven symbols
each. See [the reproduction steps](reproduction.md#existing-mingw-toolchains).

On Windows 11 the ten functional programs passed on each profile.
The system declined the optional full UTF-8 selection in each run.
Separate comparison programs checked both library versions and system
msvcrt.dll. They reproduced the difference between status and search
errors, the daylight suffix behavior, substitution during enumeration,
the untracked wide function addresses and the loss of tracking after
pushback at offset zero. The internal wide scanset probe now consumes
two UTF-16 units for a supplementary character and rejects its inverse.

### Guest results for d07f0c9

Each guest ran its matching ten functional executables. The copied
binaries were read back and matched against the clean build. All
mandatory success lines matched and all exit codes were zero.

| Guest | Programs | ANSI code page | Unavailable native selections |
| --- | ---: | ---: | --- |
| XP SP3 x86, build 2600 | 10/10 | 1251 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 10/10 | 1252 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 10/10 | 1251 | UTF-8 LC_ALL |

The optional selections above remain unqualified. The separate explicit
CP932 scanset checks passed on all three guests. The binary file tests
covered pushback at zero, rewind and sparse positions through 5 GiB + 5.
The search tests selected code page 1252 on the 1251 guests and 1251
on the 1252 guest. Each narrow search returned the three entries. The
wide search also retained the exact Japanese character.

A separate comparison executable on each guest matched system results
in 12 winter and summer conversions across six TZ strings. The original
long-pattern search returned errno 38 on both XP systems. The system
control returned 22 there and 2 on Windows 7. After the first-search
correction the adapter matched all three. The tested search errors left
_doserrno unchanged. A missing path status request set it to 2.

These are isolated CRT runs. Consumer SDKs, Wine and GitHub-only suites
are outside this verification.

## Compatibility fixes following 2803907

Linux LLVM 21.1.8 produced these kits at /project. The MinGW 13 import
slot for _wstat64i32 is the only new external definition. Its provider
is pathstat.obj. The original C ABI symbol digests remain in tests/abi.json.
The optional wcsnlen packages are unchanged.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 344 | `125dbb5eb395444bab17da5afcfef3f1be5305809023bff7c1eb9878c477d984` |
| xp-x64 | 56 | 331 | `dd80cdeb65a5caf986788e37303b559ce314044d7ed3bf2543901b151f065f5a` |
| win7-x64-mingw13 | 57 | 334 | `162323590a95a417408322e278a90804a921474e44a53aa867a309d0b127894b` |

On Windows 11 all ten functional executables passed per profile. The
system declined the optional full UTF-8 selection on each. C and C++
clients compiled with the three host header sets. The MinGW 5 and 13
_wstat calls linked against their matching kits. Windows 11 x86 native
_findfirst preserved a 2040 entry with a write time of -1. The time64
record retained 2208988800. Network error tests used Win32 status codes
directly without a live share. These are host observations. Target OS
runs and consumer SDK results below concern earlier revisions.

## Freestanding C++23 review follow-up through 2803907

The previous tests/reference.json covered the three LLVM 21.1.8 packages
built at /project. The C11 reference for this migration is ef587f5.
The 60 implementation units compile as C++23. The host supplies stack
probes and startup as before. No C++ runtime library enters the kits.

| Target | Objects | External definitions | libraries.json SHA-256 |
| --- | ---: | ---: | --- |
| xp-x86 | 58 | 344 | `bb9d666dca67fbc311f07af8f0eeb657d8d5d8613f9799de820554a888e92ed5` |
| xp-x64 | 56 | 331 | `22ff19c21b7f47db73561f5a536e3d8e1e0704231cdf97a03882a00ada96c4bb` |
| win7-x64-mingw13 | 57 | 333 | `925d0283bd488735410db77b33d13638213b658cc81410a813ec59f1b3ef25db` |

The counts exclude the optional wcsnlen archive. The installed headers,
response files and OS import libraries match the C11 packages byte for
byte. Comparing external names per object, including wcsnlen, found the
same definitions and undefined references. Linker and ABI checks passed
on all three profiles.

Compared with ce716d2, the Win7 consumer archive changed in h5_lconv.obj.
The XP libraries are byte-identical. All three package manifests changed
because they record the source digest of number.cpp. The optional libraries
and their separate manifests stayed unchanged.

The eight functional programs built at a39216c returned zero for each
matching guest. The table counts programs, not optional locale cases.
The same 24 binaries also passed on Windows 11 build 26200. There the
system CRT declined the full UTF-8 selection on each profile.

| Guest | Programs | Unavailable native selections |
| --- | ---: | --- |
| XP SP3 x86, build 2600 | 8/8 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| XP x64 SP2, build 3790 | 8/8 | Japanese LC_CTYPE and LC_MONETARY, UTF-8 LC_CTYPE |
| Windows 7 SP1 AMD64, build 7601 | 8/8 | UTF-8 LC_ALL |

The XP CRT accepted a partial UTF-8 selection. The numeric snapshot and
monetary view were still exercised. All guests ran the mandatory mixed
locale cases, x87 scan, wide-line comparisons and file status checks at
one byte and 5 GiB + 5. The Win7 run covered the eight aligned wide fields
and reuse after detach. These results cover the linked test programs.
Wine, full Qt SDKs and downstream applications were outside this run.

## Before the review fixes at ce716d2

The same eight positive programs per profile were linked against the
C11 and initial C++23 implementations. All 48 runs returned zero on
Windows 11 build 26200. Both builds passed 8/8 on Windows 7 SP1 and
7/8 on each XP guest. The initial native_locale probe required Japanese
LC_MONETARY. A separate direct system control confirmed that both XP
installations rejected this category as well as Japanese LC_CTYPE.
The probe now distinguishes those capabilities from adapter failures.

## C11 epoch, implicit conversion and enumeration at ef587f5

The previous reference covered the follow-up to 93bb92d with
Linux LLVM 21.1.8 at /project. Only difference.obj, find.obj and
wcrtomb.obj changed in the consumer archive. Both OS import libraries
changed. All three IAT archives, installed headers, ABI tags and optional
wcsnlen archives stayed identical. The new OS references are wctomb,
FindFirstFileA and FindNextFileA.

| Target | Project objects | libraries.json SHA-256 |
| --- | ---: | --- |
| xp-x86 | 58 | `04edacc923c69f6374bbdf84b2a2855805a91fa46a3339113bd8c62da999ce02` |
| xp-x64 | 56 | `bfb137dcca594b128a7ccd0acdf86bd1f611f0cdd68a91551ba71a5b573ae83d` |
| win7-x64-mingw13 | 57 | `408c5c1247c1e928b19f4a539b2310299d2b3ff3b25c92385e2e192ed149fe11` |

The eight host programs per profile passed on Windows 11. Run the
tmpfile-based programs on a drive where the system CRT can create its
temporary files. The sparse file check also requires a filesystem that
supports sparse files. The positive, native_locale and binary_large
programs now cover both orders of the epoch difference, native character
conversion and directory entries including a 5 GiB + 5 byte file.

Separate C and libc++ callers plus the sparse file check were run on
XP SP3 x86 (2600), XP x64 SP2 (3790) and Windows 7 SP1 x64 (7601).
CP1251 output wrote C0 for U+0410 on all three. CP932 output wrote
93 FA for U+65E5 on Windows 7. Both XP installations rejected the
Japanese locale, so that case remains unqualified there.
The C++ epoch checks returned 100, -100 and 0. Narrow enumeration
matched the system bytes on the three-entry fixture, including the
two lossy names. The wide search preserved all three exact names.
This only covers the tested callers. Full SDKs were not rebuilt here.

## Native boundary correction at 93bb92d

The native-boundary implementation starts at
ad9ba71e8f5556a4c330128625ba9ebcc5d214bf and now includes the one required
generic wide classification adapter for the libc++ host bridge.
It corrects FILE mode selection, native locale ownership, binary wide
units and AMD64 unwind coverage. Package names, link order, ABI tags and
58/56/57 project object counts are retained. The corrected libraries are
intentionally different from the initial publication; old host or Qt
runs do not qualify them.

The reference at 93bb92d recorded the corrected installed files, including
these libraries.json digests, for Linux LLVM 21.1.8 at /project:

| Target | Project objects | libraries.json SHA-256 |
| --- | ---: | --- |
| win7-x64-mingw13 | 57 | `4d833b1674e2870075f3ac9b346537d4fef41dd7ce838c77184e0d103febf7d4` |
| xp-x64 | 56 | `ee0655590bda50c8ca43f59932fdeee9c7076c8dc1140da62786f9a1b123aec5` |
| xp-x86 | 58 | `bcd2fca328e019ea16900198ed15fb373e070fafded67d1d3757e1bae2849268` |

All three optional wcsnlen libraries remain byte-identical to the initial
publication. The current build checks actual archive members, forbidden
static definitions, native providers, target PE floors and memmove_s
unwind entries on both AMD64 targets. Twelve C/C++ direct/imported calls
compiled from the installed locale headers passed the ABI checks.

Eight functional EXEs per target passed on Windows 11: positive, wcsnlen,
stdio_lines, seek_failure, native_locale, file_modes, binary_large and wide_ctype.
The 24/24 result includes sparse positions above 2 and 4 GiB, native
append/text behavior, a pipe retaining native I/O after ESPIPE, mixed
numeric/monetary code pages, cache lifetime and TLS record cleanup. The added wide probe checks direct/IAT calls,
C/Russian/Japanese profiles, WEOF and high code units against the existing
classification functions. Both GNU argument types are unsigned 16-bit
on the three real MinGW5/13 sysroots.
The native lconv adapter now reads the native numeric code page rather
than the LR region subset. German/1252 and mixed German/Japanese views
pass the same narrow/scalar/wide preservation checks; the explicit LR
German snapshot still returns NULL/EINVAL. Relative to the prior wide
adapter candidate, both XP kits retain every installed byte except their
manifests, whose import-source digest changed. On Win7 only the consumer
and kernel import libraries changed. The new IsValidCodePage import is
available below all supported OS floors. No explicit locale engine grew.
Native UTF-8 selection was rejected by the host system CRT and is not
qualified by this result. The old failed-seek control returned exit 4 on
all three ABIs; the corrected tests returned zero. Old wide-line control
tests failed independently on both reading and writing 0xffff.

These are host functional results, not XP or Windows 7 certification.
Longreach Qt owns its libc++ native locale/filebuf bridge, consumer maps,
clean SDK builds and target OS qualification. Its existing application
runs refer to the earlier libraries. See [review dispositions](review_resolution.md)
for outstanding evidence and explicit limitations. Runtime artifacts,
maps and host logs are excluded from Git.

## Initial publication baseline

This section records d3a9e2680a14419a1ffe98fed6f9fc71cb6fe690, before
the boundary fixes. Its hashes and six host checks are historical.

The independent public build reproduced the accepted compact packages
using Linux x86-64 LLVM 21.1.8 with the source at /project. All 63 installed
files matched, including the three libraries.json manifests and 18 core
static and system import libraries. The three optional wcsnlen archives
also matched, for 21 matching libraries in total. The source selection and
accepted target implementation bytes were retained.

| Target | Project objects | libraries.json SHA-256 |
| --- | ---: | --- |
| xp-x86 | 58 | `3bc81a2b433513cbc32572fd962f2433aea5169772c47685683cf0d4b435a9d2` |
| xp-x64 | 56 | `ea26651f865a5844ef9c5396925318319e304a7422720f0a5ebc610ca94ee8e9` |
| win7-x64-mingw13 | 57 | `35a808b7d54135b7fc78d2ee30943514f3c7e1b0f5bfbc4764d2413208203f7d` |

| Optional target | wcsnlen archive SHA-256 |
| --- | --- |
| xp-x86 | `b7c0549a9fcfb4c121b0f0ce7c9d1ef8f93f075fb2d906b33728746d2aee3630` |
| xp-x64 | `4c5dd8688fa281e1c78d8aad8127c0a21520fb71cce347832d11d0a8b2e54a9b` |
| win7-x64-mingw13 | `f8f7c114169a40a26b14bd7366f8da5a2dcef1e20583bcab1d51e9c440c63074` |

The six small positive EXEs passed on a Windows 11 host. Each target passed
the allocation, locale input, calendar, detach and shared native FILE probe,
and the direct/imported bounded wide length probe. These results qualify
the packaging and this host. They do not replace consumer runs on XP or
Windows 7. Qt application integration and target qualification stay with
Longreach Qt.

No target SDK, sysroot, Microsoft DLL or Microsoft static CRT was used to
build these kits. Native imports in the proof DLLs resolve the system
allocation and formatted output owners. Target binaries, link maps and
host logs stay outside Git. The manual source workflow has not been run
on GitHub as part of this preparation.

## Consumer entry points

Existing Qt recipes may keep using tools/h5_compact.py OUTPUT. New callers
can use tools/build.py --output OUTPUT with an optional --target. Both
produce h5-libs/xp-x86, h5-libs/xp-x64 and h5-libs/win7-x64-mingw13.
Build the optional XP AMD64 provider with tools/wcsnlen.py --output OUTPUT
--target xp-x64 and select wcsnlen/xp-x64/longreach-h5-wcsnlen.lib.
No old repository revision is needed for either build entry point.
