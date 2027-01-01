# Integrating the compatibility layer

## Installed headers and package layout

Use the include/ directory from one built or downloaded kit. The installed
headers are base.h, calendar.h, errors.h, file_contract.h, files.h,
gnu_abi.h, gnu_lconv.h, h5.h, lconv.h, locale.h, stream.h and types.h.
Packaging copies the source compact_stream.h as the installed stream.h.
The broader source stream.h and headers not listed above are outside
this installed header contract. Their presence does not add packaged API.

Each kit contains include/longreach/, lib/, libraries.json, link.rsp and
LICENSE. The manifest records the installed files and library members.
[tools/package.py](../tools/package.py) selects the implementation objects
and headers. [tools/config.py](../tools/config.py) derives all three kit
profiles from the base records in profiles.json and fixes link order.

Use the kit include path for consumers and keep its archives together.
The optional wcsnlen package has its own manifest and library.
In a downloadable ZIP the optional provider is under wcsnlen/.
See the [provider instructions](reproduction.md#optional-wide-length-provider).

## Consumer setup

Use one complete matching kit. Set _FILE_OFFSET_BITS=64 throughout.
Define _USE_32BIT_TIME_T on i686 only. Define LR_P3_LCONV only for the
152-byte layout. The latter preserves an existing caller ABI spelling.
Include gnu_abi.h after the host file declarations and gnu_lconv.h after
the host locale declarations. Keep the two ABI tags in every linked image.

Pass the application's objects before @link.rsp from the kit directory.
The response lists four project archives followed by two OS import
libraries. Keep competing providers after the intended provider and
audit the final map and all imports. The host supplies its entry point,
initialization, compiler TLS and stack probes. The i686 probe is __alloca
and the AMD64 probe is ___chkstk_ms. No host helper enters a CRT archive.

Use the system malloc/free pair and the system aligned allocation pair.
Only the owner releases an allocation or closes a FILE. The runtime has
no allocator, thread manager, command pipe or printf engine. Route
fprintf, fwprintf, vfprintf and vfwprintf to system msvcrt.dll. Check
caller format specifiers, wide arguments and locale behavior separately.

FILE views, stdio wrappers and file locks remain part of the compact kit.
An unknown FILE uses native positioning by default, including text,
append and files shared with native formatted output. The native helper
lr_stream_use_native_position explicitly restores that selection before
I/O. Native positioning has a signed 32-bit limit.
For an exclusively owned binary non-append disk FILE, call
lr_stream_use_binary_position before the first operation. This captures the
disk descriptor offset and enables the 64-bit counter. The caller must know
the mode it used to open the FILE. No private CRT fields are inspected.
Keep all subsequent cursor changes in that image's adapted operations.
If the tracked position becomes unknown, a seek first tries to recover
the logical FILE position. If the descriptor offset then exceeds 2147483647 or
the logical position cannot be obtained, the seek fails before resetting
the buffer. This includes fseek and fsetpos. A successful reposition
restores the binary counter. When recovery exceeds this limit, ftell,
_ftelli64 and fgetpos fail with ERANGE and fgetpos leaves its output
untouched. The same refusal applies when buffered output crosses the
signed-long limit while the descriptor offset still fits. Wrapped
negative native ftell values are rejected as -1/ERANGE.
This limit applies to recovery only. With a known position,
fgetpos and _ftelli64 retain the full offset and ftell checks long range.
When a tracked binary input stream has pending data and its counter
is lost, fflush recovers the logical cursor under the same limit before
discarding read-ahead. An earlier read offset is no longer reliable.
A failed descriptor seek attempts to restore the saved position.
A second device failure can prevent recovery. A failed SEEK_END after
native buffer synchronization can clear EOF and discard a character
returned by ungetc. Only the logical offset is restored on successful
rollback. Preserve any required lookahead in the caller.
Native formatting does not share the adapter's lock.
Calls and address-taken uses of getwc and putwc must resolve to the
same adapter as fgetwc and fputwc. Ordinary MinGW macro calls alone
cannot establish this. After successful pushback at zero, consume the
pushed data or rewind before querying the position. The adapter tracks
bytes returned before the start separately from the disk position.
Release borrowed views with lr_stream_forget before native close.

For binary wide lines containing the code unit 0xffff, use the explicit
binary opt-in above. Without it, fgetws and fputws follow the native
WEOF ambiguity even on a borrowed binary FILE. A line can end early
with no ferror indication. Single-unit operations retain the system
return convention in both modes. Losing a tracked offset after an I/O
failure leaves the explicit binary mode active. A complete 0xffff unit
with clear EOF and error indicators remains data. Input flush preserves
the next unread unit when the native position can be recovered. The
limits on recovering large positions still apply.

Include longreach/h5.h alone for the detach and shutdown declarations.
Keep longreach/locale.h separate from native headers that declare the
same C names using a different _locale_t. The MinGW 13 profile supplies
direct and imported _stat64i32, _wstat64i32 and _fstat64i32. Keep
the three status calls on the same kit and check their map entries.

Call lr_thread_detach on each participating worker after its last use of
this image, including host TLS destructors that call into it. Restore
private locale changes within pooled tasks. Do not automatically detach
between tasks. After joining all workers and finishing stream use, call
lr_thread_shutdown, lr_stdio_shutdown and lr_locale_shutdown in order on
the owner outside DllMain. Each linked image owns its own state.

The input adapter _sscanf_l and lr_vscan remain required by libc++
num_get for char and wchar_t. They share the project's locale state.
The optional wcsnlen provider must have a single owner in the final link.
Audit MinGW formatting separately. Its inclusion is a toolchain choice.

The Longreach locale header declares the compact explicit-locale interface.
Ordinary strcoll, wcscoll, strxfrm and wcsxfrm remain APIs of the host C
headers and provider. Locale-aware time formatting with _strftime_l and
_wcsftime_l is not supplied by this kit. Do not pass an lr_locale_t to a
foreign provider that expects a different locale object layout.
Host ctype and related headers can inline native locale field access
without an external function call. Audit and rebuild those callers with
the host bridge; symbol selection alone cannot make such code compatible.
Disabling macros also requires explicit providers for the remaining calls.
The compact layer does not supply every named narrow ctype predicate.
For wide C classification the adapter calls system iswctype with the
UTF-16 unit and mask only. The LR handle stays local. Narrow C
classification retains its ASCII table. Named LR locales keep their
existing Windows character properties.

## Native and explicit locale state

Implicit setlocale and _wsetlocale belong to the system on all profiles.
The host serializes their scoped use and restores the previous selection.
All callers and separately linked images must agree on synchronization.
The LR _configthreadlocale call controls LR ambient state only. It cannot
isolate native printf, strftime or multibyte operations on another thread.
The libc++ host bridge must handle native synchronization explicitly.

LR explicit handles remain independent. _get_current_locale snapshots the
native selection of all five categories into such a handle. The supported
profiles are C, English/1252, Russian/1251, Japanese/932 and their existing
UTF-8 variants when native selection accepts them. Unsupported names fail
with NULL and EINVAL, without a silent C fallback. NULL in an LR _l call
still selects LR ambient state. A native snapshot requires a nonnull handle.

The implicit wcrtomb_s adapter uses the system wctomb conversion under
the current native LC_CTYPE. As with other native operations the host
serializes locale changes. The supported encodings are stateless. The
explicit LR handles and lr_set_ctype remain independent. Do not change
the LR path code page to make a C++ output stream follow its locale.

XP localeconv stays native. MinGW 13 AMD64 uses a 152-byte ABI view of the
native 88-byte prefix. The adapter preserves all ten narrow strings and
eight scalar bytes, and converts eight wide counterparts using the native
numeric and monetary code pages respectively. The adapter obtains these
from the canonical native category result: C uses the installed ACP;
other names require a numeric suffix and an installed WinAPI code page.
It does not use LR's explicit region subset. Native German/1252 therefore
works here even though its LR explicit snapshot remains unsupported.
Unknown native name forms or unsupported conversion code pages fail
explicitly; they never select a regional default or C fallback.
The view and its copied
strings are owned by the current thread until its next localeconv call,
detach or shutdown. It uses system allocation and the existing calendar
TLS record without changing borrowed tm and time-string storage. Conversion
or allocation failures are explicit errors. Callers must check the result.

## Input sets and calendar settings

For decimal floating input the scanner consumes an exponent marker
and optional sign even if no digits follow within the field. For example,
scanning "1e+2" with "%3lf%n" assigns 1 and reports three input bytes.
This matches the tested system sscanf. The end pointer from _strtod_l
on "1e+" still points at e. LR also supports hexadecimal floating input
for GNU clients, including x87 precision. An incomplete hexadecimal
exponent leaves the cursor before p. The older system scanners tested
here consume only the initial zero of "0x1p+2".

The narrow _sscanf_l accepts reversed ranges such as [z-a]. For %l[
the format set and input are decoded using the explicit character locale.
The field width limits UTF-16 output units and %n counts input bytes.
Ordinary narrow %[ compares bytes. In CP932 a trail byte equal to
the closing bracket can end the format set. Use %l[ for character sets
that need decoding.

For narrow-to-wide input a decoding failure sets EILSEQ and stops
before counting the failing field or processing a following %n. The
return value is EOF before any completed conversion, otherwise the
number of prior assignments. Discard any partial output of that field.
Whitespace and insufficient width for a complete UTF-16 pair remain
ordinary stopping conditions. This is the LR explicit locale contract
even on systems that cannot select UTF-8 in the native CRT.

A three-letter TZ label with no offset uses zero bias, including UTC and
GMT. Use an explicit offset for zones such as PST8. A signed offset
can include minutes and seconds. Positive offsets are west of UTC.
After the offset, three daylight letters select the recurring post-2007
US transition rule. Remaining characters are ignored. In particular,
EST5EDT4 and EST5EDT,M3.2.0,M11.1.0 select the same rule as EST5EDT.
There is no POSIX rule interpreter or historical time-zone database.
An absent, malformed or oversized value (32 or more UTF-16 units)
selects the Windows zone, with PST8PDT as the last resort if the
Windows query fails. The host owns process-wide environment changes.

## Epoch and directory records

The GNU difftime paths accept epoch zero on either side, as observed in
system msvcrt.dll. Negative timestamps still use the invalid-argument path.

_localtime32 can consume positive timestamps through 2147483647.
The _mktime32 and _mkgmtime32 ceiling is 2147471999 seconds UTC.
For a round trip past that date use the 64-bit functions.

The signed 32-bit size in a 64i32 status record cannot hold 2 GiB.
The three path and descriptor forms return -1 with ERANGE on overflow,
leaving the record unchanged. Legacy system status calls can return
a negative wrapped size. Use _stat64 and its wide or descriptor forms
to obtain the actual length.

The unsigned 32-bit find size is the low DWORD. Use a 64-bit size record
for the actual length. A time32 search reports -1 for each timestamp
outside its range and continues enumerating entries. Use a time64 search
to retain the full date.

For narrow, wide and descriptor status queries, a time32 field above
2147483647 seconds is returned as -1. The other fields remain available
if the record fits its size type. This includes plain stat on the XP
x86 profile. On XP SP3 x86, native status returned -1 for a file dated
2040 but wrapped 2147483648 to -2147483648. LR consistently uses -1
above the boundary. Choose time64 for exact dates beyond it.

With LR C selected, narrow search, stat and utime follow the process file
API mode. In ANSI mode they use the system ANSI page. In OEM mode the
search uses wide APIs and converts both the pattern and result using
GetOEMCP. System fopen and _open followed the OEM page on the tested
XP, Windows 7 and Windows 11 installations. On the Windows Server 2022
CI host both used ANSI even in OEM mode. The same bytes can identify
different files. Use wide enumeration and wide opening for reliable
identity across system CRT versions. Keep the process mode and LR
encoding stable through enumeration and reopening.

A named LR locale keeps its own page across mode changes. When that
page differs from the native file page, passing a narrow result to
system fopen or _open can select another file even if conversion was
lossless. Use wide paths throughout in that case. The dedicated
lr_u8stat64 input remains UTF-8 in either mode.
The OS may return a lossy name, including question marks.
Never use such a spelling to identify or reopen a file unambiguously.
Use the wide search and wide file APIs for lossless names. With an
explicit LR code page different from the system ANSI page, Windows
converts the wide result and supplies the code page's default character
for unrepresentable characters. This lets enumeration continue. The
fixed byte buffer must still hold the converted name and terminator.
A conversion failure or insufficient space is distinct from ENOENT.

For pipes the four descriptor status layouts report bytes available
to read at the handle via PeekNamedPipe. Data already buffered by FILE
is outside that count. A failed query, including on a disconnected end,
leaves the count at zero. The count can change before the next read.

Path status opens the final entry with FILE_FLAG_OPEN_REPARSE_POINT.
For a junction or symbolic link, the result describes the link itself
even after the target disappears. Intermediate directories are resolved
by Windows. An open descriptor still describes its underlying handle.
Code that needs the target's length can open it and use _fstat64.
No search by pattern is used to recover a missing path.

For a missing file, a path status call reports ENOENT and the Windows
lookup error in _doserrno. Windows ERROR_INVALID_NAME, including the
tested star and question mark patterns, maps to ENOENT and DOS error 2.
Windows parses extended path prefixes before this translation. LR status
never searches for a substitute file when given a DOS wildcard such as
the less-than sign. A search miss and normal end of enumeration
report ENOENT without overwriting _doserrno. A search pattern that
triggers Windows error 206 on XP returns EINVAL. The same test can
report ENOENT on a newer host. Other network and device errors have
not been exhaustively compared.
