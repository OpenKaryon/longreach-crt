# Review dispositions for the compact layer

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
| Time boundary observations | No implementation change | The narrower _mkgmtime32 maximum and zero/negative difftime rejection match the selected documented Microsoft contracts below. They are intentionally different from the full positive gmtime32 input range. |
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
rejects zero or negative arguments. The [scanf width documentation](https://learn.microsoft.com/en-us/cpp/c-runtime-library/scanf-width-specification?view=msvc-170)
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

An independent early bridge probe using retained libc++ exits with an
access violation on both AMD64 profiles. The consumer localized the read
to a MinGW ctype inline macro that treats the four-byte LR locale key as
a native _locale_t structure. This is an open SDK integration blocker.
Retained compiled inline bodies must be rebuilt with a consistent bridge;
disabling header macros cannot repair an existing object archive.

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
