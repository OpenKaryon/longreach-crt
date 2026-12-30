# Reproducing accepted packages

The source and compiler flags of the accepted compact libraries are kept
unchanged. tests/reference.json records every accepted installed file and
the three package manifest digests. Source and include paths are recorded
in the manifests. For an exact comparison use Linux x86-64 with LLVM
21.1.8 and source mounted at /project. Set LLVM_BIN=/opt/llvm-21/bin when
using that compiler layout. No network is needed for the build.

    python3 -B tools/build.py --output /output
    python3 -B tools/verify.py /output

The verifier compares the installed file sets and hashes, including four
project archives and two system import libraries per target. The manifest
separates object sources, extra flags, host stack references and generated
OS imports. Build proof DLLs and maps stay outside the installed kits.
The proof checks required native owners and target PE versions.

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
The archive matches the accepted optional archive. Its new manifest
describes the independent build and differs from the earlier supplement.

## Positive consumer checks

    python3 -B tools/check.py /output

This links two small EXEs per target using only installed headers and
archives. The main probe checks system allocation pairs, locale numeric
input, UTC calendar fields, detach and a FILE shared with native formatted
output. The second probe checks direct and imported bounded wide length.
Only the separate test import library supplies exit, puts, tmpfile and a
native close alias. Neither it nor the test stack helper enters a kit.
On a compatible Windows host run positive.exe and wcsnlen.exe from each
/output/positive/TARGET directory. Each must print its success line and
return zero. Hashes of the EXEs and maps are recorded beside them.

The GitHub source workflow is manual. No workflow runs merely from adding
this file. Security test suites are reserved for separately authorized
GitHub runs.
