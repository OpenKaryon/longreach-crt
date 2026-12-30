// SPDX-License-Identifier: MIT
#ifndef LONGREACH_METADATA_API_H
#define LONGREACH_METADATA_API_H

/* Select once, before the first time, stat, utime or find declaration.
   Only functions with project COFF import pointers carry this attribute. */
#ifdef LR_METADATA_INDIRECT
#define LR_METADATA_API __declspec(dllimport)
#else
#define LR_METADATA_API
#endif

/* Keep the public C spelling even when the GNU i686 slot omits the
   time32 suffix. Clang requires the complete decorated assembler label. */
#if defined(LR_METADATA_INDIRECT) && defined(__MINGW32__) && defined(__i386__) && \
    (!defined(LR_FILE_TIME_BITS) || LR_FILE_TIME_BITS == 32)
#define LR_METADATA_TIME32(legacy) __asm__("_" #legacy)
#else
#define LR_METADATA_TIME32(legacy)
#endif

#endif
