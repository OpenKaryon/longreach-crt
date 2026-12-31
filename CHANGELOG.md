# Changelog

## Unreleased

- Follow the native character locale in wcrtomb_s and preserve the
  independent explicit locale API.
- Accept the Unix epoch in both positions of _difftime32 and _difftime64.
- Keep enumerating large files with legacy size fields and use Windows
  narrow names for default searches. Wide searches preserve Unicode.

Prepare the compact MIT compatibility layer and three accepted Windows
ABI profiles for initial publication. Preserve the accepted libraries,
add an independent LLVM build and optional wcsnlen target, and document
ownership, reproducibility and consumer qualification boundaries.
