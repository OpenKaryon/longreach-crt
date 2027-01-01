# Review dispositions for the compact layer

## Review of c671671

See [verification](verification.md#follow-up-to-c671671) for the controls.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | Incomplete map routes | Confirmed. Check imported block I/O slots and the Win7 localeconv function in addition to the existing providers. Reject missing, changed and duplicate entries. |
| 2 | Enumeration completion | Confirmed a test gap with synthetic EIO and duplicate records. The actual enumeration passed. Require ENOENT and exactly one record of each expected size, with a matching large-file name. |
| 3 | Future time32 expectations | Confirmed false failure 54 for a file dated in 2040. Project each time32 field independently. Repeat the status test on a real future-dated file. |
| 4 | Git hook interpreter | Python 3.6 fails to import the hooks. Python 3.11 installs them. Document Python 3.10+ for the developer tool, keeping Python 3.6 for the kit build. |
| 5 | C++ stream conversion | Added an optional external client. Verify codecvt output and disk bytes after wofstream close with opposing native and LR ambient encodings. Unavailable Japanese selections remain skips. |
| 6 | Buffered LONG_MAX recovery | Confirmed a wrapped negative position while the physical cursor still fits. Normalize the failure to -1/ERANGE and preserve the caller cookie and descriptor position. |

The only runtime implementation change in this pass is position recovery.
The SDK and external C++ standard library remain test-client dependencies.

## Review of 751f371

See [verification](verification.md#follow-up-to-751f371) for the controls.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | Binary 0xffff after loss of position | Confirmed with the lost counter injected before each operation. Keep binary handling and mark pending input even when the offset is unknown. |
| 2 | Narrow I/O through consumer headers | Coverage gap. Existing calls selected the expected LR functions. Verify four routes and cursor changes during data transfer in a separate small file. |
| 3 | Locale providers through consumer headers | Coverage gap. Verify import slots, function owners, decimal fields, explicit classification and conversion bytes. Keep native localeconv on XP. |

The default tests also verify all seven providers without a target SDK.
The optional client test is the only one that checks actual SDK macros.

## Review of 26fac1c

See [verification](verification.md#follow-up-to-26fac1c) for the controls.
This pass covers the first five findings.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | Failed SEEK_END with pushback or EOF | System fseek also discarded the pushed byte and cleared EOF. Keep LR logical position rollback. Cover both states and document its limits. |
| 2 | Unread pipe data | Confirmed. Use PeekNamedPipe for descriptor status. Compare all four layouts against the system on a partially read pipe. |
| 3 | Incomplete decimal exponent | Confirmed a cursor difference. Consume the marker and optional sign in scan fields. Preserve _strtod_l and GNU hexadecimal support. |
| 4 | Python 3.6 SDK check | Reproduced on MinGW 13. Use universal_newlines for the SDK library path query. Both XP routes already passed. |
| 5 | Status of links | Confirmed for junctions on XP and Windows 7 and for symbolic links on Windows 7. Query the final entry directly even if its target is absent. No wildcard fallback. |

## Review of db7b864

The [Server 2022 control](https://github.com/OpenKaryon/longreach-crt/actions/runs/53056754506)
showed that system fopen and _open selected the ANSI file in OEM mode
even on a literal name before enumeration. Both reads succeeded. The
[corrected test](https://github.com/OpenKaryon/longreach-crt/actions/runs/53057308010)
requires the same result for the returned bytes and checks LR identity
separately against the wide paths. No library change was needed for CI.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | Joint stat provider | Confirmed the MinGW 13 wrapper calls LR _stat64 in a joint image. XP calendar calls still use system imports. Added a joint link and provider checks. |
| 2 | Narrow _utime64 | Both wide paths retained the expected dates in ANSI and OEM modes, including a named LR locale in OEM mode. Added regression checks. |
| 3 | time32 status | Reproduced rejection of the entire record. Preserve it and report -1 per overflowing date. See the [XP boundary difference](integration.md). |
| 4 | Binary input flush | Reproduced repeated and skipped bytes after injecting counter loss. Recover the logical input position before discarding read-ahead. Ordinary counter loss remains unproven. |
| 5 | GNU fpos_t | Confirmed the type, size and alignment in C and C++ on all three SDKs. Added a runtime round trip above 4 GiB. |

## Review of 6cb1f1c

See [verification](verification.md#follow-up-to-6cb1f1c) for the controls.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | Unknown binary counter | Reproduced by injection. Keep the positioning contract on fseek, fsetpos, ftell and fgetpos. An ordinary failure leading to counter loss remains unproven. |
| 2 | OEM native reopen | Reproduced. Default C paths now follow the process file page. Named LR locales keep their selected page and need wide reopening when it differs. This supersedes the earlier ANSI default in OEM mode. |
| 3 | Status controls | No sharing discrepancy on the held file. Correct the invalid-name error pair for wildcard patterns. Preserve exact file identity for other invalid spellings. |
| 4 | Wide C state | Added direct and indirect mask and case checks across a native LC_CTYPE change. No implementation change. |
| 5 | GNU consumers | Verify 34 references with separate checks for LR and SDK providers. Verify the direct wide constructor through the installed LR header. |
| 6 | Epoch zero | Mark the historical decision below as superseded. Both argument positions accept epoch zero. |

## Review of 64ffe3c

See [verification](verification.md#follow-up-to-64ffe3c) for the guest
controls and the clean package comparison.

| # | Finding | Resolution |
| --- | --- | --- |
| 1 | OEM file mode | Reproduced on all three guests. Use wide search and explicit conversion when the ANSI entry points would interpret OEM input. |
| 2 | CP932 narrow set | Native sscanf has the same byte behavior. Keep the narrow result and check the decoded wide result separately. |
| 3 | Malformed UTF-8 | A prefix was counted as a complete field. On narrow-to-wide decoding failure stop with EILSEQ and retain the prior assignment count. No native UTF-8 parity claim. |
| 4 | Wide C classification | System masks differed for five of eight sampled units. Delegate this case to iswctype. Keep narrow C unchanged. |
| 5 | Failed seek | Reproduced by injecting an unknown counter. Recover the logical position before synchronization. The original cause of counter loss was not induced through public calls. |
| 6 | GNU search providers | Check nine more map entries for each C and C++ client with actual headers. No missing provider found. |
| 7 | External long double | Check storage, precision and exponent range with the installed compiler drivers. |
| 8 | Signed status size | Test the last representable size and overflow through narrow, wide and descriptor calls. Keep the explicit error on overflow. |
| 9 | Time32 | Test _localtime32 and the distinct _mktime32 ceiling in UTC and PST8. Keep the [documented limit](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/mktime-mktime32-mktime64?view=msvc-170). |
| 10 | Optional output | Reject undeclared skips, repeated reasons and missing mandatory output. |

The other observations concern the documented TZ length limit, bounded
narrow name storage, explicit localeconv failures and internal-only header
declarations. The installed stream header still comes from compact_stream.h.

## Review of cb5a891

| # | Finding | Resolution and evidence |
| --- | --- | --- |
| 1 | Scalar lconv comparison | The old test indexed beyond a single char member. Compare the eight members by name. This was a test defect. |
| 2 | Explicit narrow search | A substitution produced EILSEQ on the first or a later match. Preserve the Windows conversion result. Test an isolated match, a three-entry scan and the exact wide name. |
| 3 | UTF-16 scansets | Decode both sides of wide-to-narrow matches as scalars. Exercise a supplementary pair, an inverted set, a descending range, width and %n. The public narrow entry also checks UTF-8 and CP932. |
| 4 | Wide function addresses | MinGW expands plain calls but references getwc and putwc when their addresses are taken. Supply both direct and imported forms and check the position after each operation. |
| 5 | TZ suffix | Recognize the daylight label prefix. Compare winter and summer conversions and round trips. Explicit transition dates remain unsupported. |
| 6 | Incomplete include flag | Reject empty or split -I in a manifest. The generator always emits the joined form. |
| 7 | File errors | A failed path lookup left stale _doserrno. Publish the OS error on path failure. The 299-byte pattern matched on Windows 11 but exposed EINVAL on both XP systems. Map error 206 specifically for the first search and compare the result with native _findfirst64 on each host. |
| 8 | Pushback at zero | Track pushback separately and reset it on seek or rewind. Check consumption, discard and subsequent large positions. |
| 9 | Real MinGW headers | The optional check_mingw.py test compiles C and C++ and inspects linked providers. It exposed two additional MinGW 13 import slots for _stat64i32 and _fstat64i32. |
| 10 | Alternate timezone storage | Three unreferenced const slots had internal linkage. Require external linkage and inspect their COFF names separately. The alternative object stays outside every kit. |
| 11 | Earlier libc++ failure | Record the consumer's corrected bridge result below. Current SDK qualification is separate. |

## Review of 2803907

| Finding | Disposition |
| --- | --- |
| time32 directory searches | Test first and subsequent matches across a 2040 timestamp. Return -1 in the affected field only. |
| Descending ranges | Match both orders, including inverted sets. |
| Owner cleanup | Include h5.h for all shutdown declarations alongside system headers. Keep the two locale handle types separate. |
| Wide scan destinations | Decode narrow sets with the explicit code page. Exercise ASCII, CP1251 and UTF-8. |
| Installed include roots | Exercise missing and ambiguous roots as well as relocation. |
| Calendar and locale coverage | Check transitions and calendar round trips, time strings, collation keys and conversions. |
| Bare TZ labels | Match zero bias for three-letter labels such as UTC. |
| Wide stat | MinGW 5 x64 references the direct symbol. MinGW 13 requires an additional import slot. Check its exact owner. |
| Missing network paths | Exercise Win32 codes 53, 67 and 161 offline and require ENOENT. |

## C++23 review of ce716d2

| Finding | Disposition |
| --- | --- |
| Arithmetic beyond the lconv header | Address narrow and aligned wide strings from the original allocation. Check alignment, lifetime and values of the extended view. |
| Japanese categories missing on XP | Query native support per category. Require both mixed monetary views if available. Always run additional mixed views with installed Western and Russian locales. |
| ABI checks based on aggregate names | Preserve the definition and reference sets for each C11 object. Check pointer width and long double layout on both sides, with an exact x87 scan in a C client. |
| Missing stat paths | Exercise stat, wstat and fstat on the same small and large files. Compare sizes, mode and timestamps. |
| Wide lines without binary tracking | Keep native behavior, compare both directions with direct system calls and document the opt-in below. |
| Borrowed FILE retained after a test close | Release the first append fixture view before closing the system FILE. |
| Internal C++ function names | Apply the static provider checks to demangled function names in addition to raw names. |
| Optional provider metadata | Verify the SHA-256 of wcsnlen.json independently of the archive digest. |

See [verification](verification.md) for the runs and remaining coverage limits.

## Follow-up to 93bb92d

Native tests of GNU callers supersede the earlier decision about zero
in difftime. The system function accepts epoch zero. A C++ caller linked
to the previous kit returned zero with EINVAL for difftime(100, 0).
The adapter now accepts either operand at the epoch. The documented
_mkgmtime32 range and the treatment of negative operands are unchanged.

Native wctomb now supplies the implicit conversion for wcrtomb_s. The
directory adapter retains the low DWORD in legacy size fields and asks
Windows for the default narrow name. See [integration](integration.md)
for the distinction between ANSI enumeration and lossless wide names.

## Earlier review of d3a9e26

Scope: public d3a9e2680a14419a1ffe98fed6f9fc71cb6fe690, independently
reviewed with gpt-6.3-astra at high effort. This record distinguishes
corrected defects from intentionally retained compatibility and missing
consumer evidence. The follow-up above covers the subsequent joint review.

| Finding | Disposition | Evidence and remaining limit |
| --- | --- | --- |
| Append/text position counter | Corrected | Borrowed FILE defaults to native. Explicit binary non-append opt-in is required before I/O. Native append, CRLF and cookies pass host probes. |
| Native and LR locale mismatch | Corrected boundary, consumer work remains | Native setlocale/_wsetlocale on every profile; native localeconv on XP; native-backed 88-to-152 adapter on MinGW13. _get_current_locale snapshots supported native categories. _configthreadlocale controls LR state only. The libc++ host must serialize scoped native changes. |
| Unsupported public locale declarations | Removed | Target consumer audit found no references to the six declarations. Four required _l collate functions remain. Installed C/C++ direct and imported calls compile on all three ABIs. This does not remove system C APIs. |
| Binary 0xffff stops wide lines | Corrected for tracked binary streams | Explicit binary opt-in preserves complete units. Borrowed native-mode streams match the system fgetws and fputws behavior, including early termination. Single-unit WEOF ambiguity remains. |
| Failed SEEK_END loses position | Corrected for known tracked binary position | Restore the previous logical byte position after failed descriptor movement and retain errno. Old control fails on all three ABIs; fixed next-read checks pass. No promise to preserve every private CRT EOF/pushback flag after an unsuccessful native seek. |
| Short input to %2c | Retained compatibility, ISO difference recorded | System msvcrt.dll on the Windows 11 host returns one assignment for A with %2c, leaves the second destination byte unchanged and writes no terminator. The LR scanner has the same observed short-input rule. This is not a claim of ISO C conformance or proof for every target CRT revision. libc++ numeric %p is unaffected. |
| Time boundary observations | No implementation change | The narrower _mkgmtime32 maximum remains. The [GNU follow-up](#follow-up-to-93bb92d) superseded the original zero rejection in difftime. Negative arguments remain invalid. |
| Relocated installed-header check | Corrected | Installed include root is selected from the recorded flag rather than the current checkout path. The unit test covers a foreign recorded root and rejects missing/ambiguous include roots. |
| Missing individual AMD64 unwind proof | Confirmed and corrected | Both old AMD64 proof DLLs lacked memmove_s coverage. Remove the special split-function flag and require that function's exact map address in the runtime table. Every functional EXE also receives PE/import/entrypoint unwind checks. |

The FILE opt-in helper returns -1/ESPIPE for a non-disk device, preserving
the native view so a caller can keep using a pipe. NULL uses EINVAL;
invalid descriptors/handles use EBADF; allocation and other native failures
remain ENOMEM/EIO or the descriptor error. No private FILE fields are read.
The caller guarantees exclusive binary non-append mode and no prior I/O.
Native text, append and mixed-format streams above the signed 32-bit
position range remain unsupported. No fopen or formatting engine is added.

Native snapshots support the existing C, English, Russian and Japanese
profiles, including their UTF-8 forms only when the system CRT accepts
them. Other names fail explicitly with NULL/EINVAL. NULL in an LR _l call
still selects LR ambient state; it is not a native snapshot. All native
locale queries require the host's external serialization. A libc++ mutex
does not isolate arbitrary C callers or separately linked images.

The MinGW13 localeconv view copies all ten narrow values and eight scalars,
and converts eight wide values with native LC_NUMERIC/LC_MONETARY code
pages. Its cache uses native allocation and existing calendar TLS, and
expires at the next localeconv, detach or shutdown. Calendar/time buffers
remain separate. Its code-page selection is independent of the LR region
subset: it strictly reads the native numeric suffix (C uses GetACP),
checks IsValidCodePage, and rejects unrecognized forms explicitly. Tests
cover C, Russian/1251, German/1252, mixed English/1252 and Japanese/932,
mixed German/1252 and Japanese/932, a still-unsupported LR German snapshot,
and cleanup. This adds no explicit German locale implementation. They do
not establish support for all native locale names.

## Reference contracts and retained scope

The documented [_mkgmtime32 range](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/mkgmtime-mkgmtime32-mkgmtime64?view=msvc-170)
ends on January 18, 2038 at 23:59:59 UTC (2147471999). The documented
[_difftime32/64 validation](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/difftime-difftime32-difftime64?view=msvc-170)
describes the older validation rule used for the initial comparison.
The [GNU follow-up](#follow-up-to-93bb92d) takes precedence for this kit.
Epoch zero is accepted on either side. The [scanf width documentation](https://learn.microsoft.com/en-us/cpp/c-runtime-library/scanf-width-specification?view=msvc-170)
describes the Microsoft interface; short %c input above is explicitly
recorded as observed system behavior, not inferred ISO conformance.
[GetFileType](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfiletype)
distinguishes an unknown type from a native query error through GetLastError.
The [native setlocale query contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setlocale-wsetlocale?view=msvc-170)
provides the current category selection. [IsValidCodePage](https://learn.microsoft.com/en-us/windows/win32/api/winnls/nf-winnls-isvalidcodepage)
checks whether the selected page is installed; its documented minimum is
Windows 2000, below all three target floors.
These references are contracts, not incorporated implementations.

The layer still contains no allocator, printf engine, command pipe or
thread manager. Source/object membership and ABI floors remain explicit.
No broader standalone CRT or new runtime infrastructure is planned here.

## Stop criterion and remaining qualification

This correction stops after the listed source defects, three compact kits,
twelve installed-header compilations, exact package digest comparison,
the two selected AMD64 unwind checks, and 24 ordinary host functional runs.
A failed check gets one repeat after its identified correction. No new
feature ideas or additional client profiles enter this correction.

An early experiment with retained libc++ objects failed on both AMD64
profiles. A MinGW ctype macro read the four-byte LR locale key as a native
_locale_t structure. The consumer rebuilt the affected translation units
with a consistent ctype bridge and reported no repeat of the access
violation on the three profiles with 93bb92d on Windows 11. The separate
filebuf CRLF observation was outside that fix. Rebuild any objects that
still embed the old macro. This historical result cannot qualify a new SDK.

A read-only symbol audit of all three kits confirms direct and IAT
providers for _isctype_l, _tolower_l, _toupper_l, nine supplied wide
classification functions, _towlower_l, _towupper_l and _mbtowc_l. The
consumer-required _iswctype_l now forwards to that existing classification
core with direct and IAT entries; wint_t and wctype_t are both unsigned
16-bit on the audited MinGW5/13 profiles. It adds no classification engine.
The twelve named narrow predicates and _iswalnum_l, _iswgraph_l,
_iswblank_l and _isleadbyte_l are not direct LR providers.
Disabling macros alone must not send LR handles to native fallbacks.
The host bridge must route required operations to supported LR functions
and audit actual headers, objects and final providers. Only that required generic forwarding entry was added; no native-layout
facade or other unsupported API was added for this SDK issue. No replacement public
pin or large SDK build is qualified by the 24 host checks.

Consumer evidence remains with Longreach Qt: actual MinGW headers and
providers, libc++ locale/filebuf bridge, FILE-backed QFile and filesystem
cases, clean three-profile builds and native XP/Win7 runs. Earlier Qt runs
are not evidence for the corrected kits. Full DST/TZ matrices, unsupported
locale expansion, unmanaged native-locale concurrency and an independent
second review remain explicit follow-up evidence or backlog. Security,
race, ACL and negative TLS suites are reserved for authorized GitHub runs.
No SDK/VM or broad consumer requalification was performed by this change.
