// SPDX-License-Identifier: MIT
#ifndef LONGREACH_FILE_CONTRACT_H
#define LONGREACH_FILE_CONTRACT_H

/* For freestanding GNU clients with an explicit ABI. Clients which use
   native declarations should include longreach/gnu_abi.h instead. */
#if !defined(__clang__) || !defined(__MINGW32__) || !defined(_WIN32)
#error Longreach file contracts require Clang targeting Windows GNU
#endif

#if LR_FILE_TIME_BITS == 32 && defined(__i386__)
#define LR_PRIVATE_TIME "t32"
#elif LR_FILE_TIME_BITS == 64
#define LR_PRIVATE_TIME "t64"
#else
#error Select a supported LR_FILE_TIME_BITS value
#endif

#if LR_FILE_OFFSET_BITS == 32
#define LR_PRIVATE_OFFSET "o32"
#elif LR_FILE_OFFSET_BITS == 64
#define LR_PRIVATE_OFFSET "o64"
#else
#error Select a supported LR_FILE_OFFSET_BITS value
#endif

/* Clang's GNU driver does not enable the MS detect_mismatch pragma by
   default. Emit only the COFF metadata consumed by LLD. */
__asm__(".pushsection .drectve,\"yn\"\n"
        ".ascii \" /FAILIFMISMATCH:LongreachFileABI=" LR_PRIVATE_TIME LR_PRIVATE_OFFSET "\"\n"
        ".popsection");

#undef LR_PRIVATE_TIME
#undef LR_PRIVATE_OFFSET
#endif
