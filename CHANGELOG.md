# Changelog

## Unreleased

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
