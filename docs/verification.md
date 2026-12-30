# Candidate verification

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
