# Changelog

## Unreleased

- Build the compact layer and optional wcsnlen provider as freestanding
  C++23. Keep C entry points, import slots, layouts and OS ownership.
  Update the package hashes together when changing a consumer pin.
- Check external names and system references against the C11 baseline.
  Reject dynamic initialization, static destructors and compiler TLS in
  implementation objects.

- Follow the native character locale in wcrtomb_s and preserve the
  independent explicit locale API.
- Accept the Unix epoch in both positions of _difftime32 and _difftime64.
- Keep enumerating large files with legacy size fields and use Windows
  narrow names for default searches. Wide searches preserve Unicode.
