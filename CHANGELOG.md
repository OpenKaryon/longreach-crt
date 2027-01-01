# Changelog

## Unreleased

- Reject wrapped native ftell results during position recovery.
- Validate both IAT and direct providers, large-file enumeration
  completion and time32 projection for future timestamps.
- Add an optional external codecvt and wofstream client. Clarify the
  Python version required to install developer Git hooks.

- Preserve 0xffff in binary wide lines and keep the next unread unit
  across input flush even when the tracked position has been lost.
- Check narrow I/O and locale providers in the SDK-free link maps and
  in optional external C and C++ clients.

- Report unread pipe bytes in descriptor status and query the final
  link itself in path status, including dangling junctions and symlinks.
- Match system scanf consumption of an incomplete decimal exponent
  while preserving the string conversion end pointer.
- Cover pushback and EOF on failed binary end seeks. Restore Python
  3.6 compatibility in the MinGW 13 client check.

- Preserve time32 status records for files dated beyond 2038. Mark
  individual dates above 2147483647 seconds with -1.
- Recover a lost tracked binary input position before flushing read-ahead.
- Check native narrow reopen policy separately from LR path identity on
  ANSI and OEM systems. Verify timestamp updates through both wide names.
- Check joint MinGW and LR symbol providers and add runnable C and C++
  clients for fpos_t round trips beyond 4 GiB.

- Recover a lost binary FILE counter on fseek and fsetpos. Check ftell
  and fgetpos against the same recovery limit as _ftelli64.
- Follow the process ANSI/OEM file mode for default C paths, including
  stat and utime. Explicit LR code pages stay fixed. Report invalid
  status names such as wildcard patterns with ENOENT and DOS error 2.
- Check wide C classification across a native locale change and trace
  34 references per C and C++ client with the three supported SDKs.

- Keep narrow searches consistent with stat and utime in OEM file mode.
  Use system iswctype for wide classification in the C locale.
- Report narrow input decoding failures during wide scans and preserve
  the logical binary position on failed seek after a lost counter.
- Check external x87 and search ABIs, 2 GiB and time32 boundaries and
  the exact set of optional Windows test messages.

- Keep binary FILE cursors in sync across wide function pointers and
  pushback at zero. Provide all three MinGW 13 status import slots.
- Continue searches across lossy code-page conversions. Preserve the
  Windows error from failed path status requests and match XP search
  errors for oversized patterns.
- Match UTF-16 scansets by scalar for narrow output and recognize
  the daylight prefix in extended TZ strings.
- Verify optional real MinGW callers, legacy timezone linkage, named
  lconv fields and the installed include flag format.

- Keep time32 directory searches running across timestamps beyond 2038.
  Translate missing network names and paths to ENOENT.
- Accept descending scan ranges and decode multibyte sets for wide output.
  Honor bare TZ labels and cover calendar, locale and conversion behavior.
- Declare all owner shutdown functions in h5.h. Add the MinGW 13 import
  slot for _wstat64i32. Refresh the three kit manifests together.

- Build all three kits on Linux and verify their reference digests in CI.
  Exercise functional and security checks on hosted Windows. Package
  reproducible per-profile ZIPs with checksums after both suites pass.

- Build the compact layer and optional wcsnlen provider as freestanding
  C++23. Keep C entry points, import slots, layouts and OS ownership.
  Update the package hashes together when changing a consumer pin.
- Check external names and system references against the C11 baseline.
  Reject dynamic initialization, static destructors and compiler TLS in
  implementation objects.
- Lay out the MinGW 13 lconv strings relative to the allocation base.
  Keep native ownership and the existing per-thread view lifetime.
- Check external names per object, demangled internal function names,
  the optional provider manifest and the x87 payload in a C caller.
- Exercise stat layouts and native wide-line parity. Report unsupported
  locale categories separately from mandatory mixed-category checks.

- Follow the native character locale in wcrtomb_s and preserve the
  independent explicit locale API.
- Accept the Unix epoch in both positions of _difftime32 and _difftime64.
- Keep enumerating large files with legacy size fields and use Windows
  narrow names for default searches. Wide searches preserve Unicode.
