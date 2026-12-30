# Candidate verification

## Native boundary correction

The native-boundary implementation starts at
ad9ba71e8f5556a4c330128625ba9ebcc5d214bf and now includes the one required
generic wide classification adapter for the libc++ host bridge.
It corrects FILE mode selection, native locale ownership, binary wide
units and AMD64 unwind coverage. Package names, link order, ABI tags and
58/56/57 project object counts are retained. The corrected libraries are
intentionally different from the initial publication; old host or Qt
runs do not qualify them.

tests/reference.json records the corrected installed files, including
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
