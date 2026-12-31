// SPDX-License-Identifier: MIT
#ifndef LONGREACH_ENCODING_PRIVATE_H
#define LONGREACH_ENCODING_PRIVATE_H
#include "locale_private.h"

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned, unsigned long, const char *,
                                                      int, lr_wchar_t *, int);

/* One complete scalar. A zero byte count indicates a conversion error. */
unsigned lr_decode_scalar(unsigned cp, const char *src, lr_size_t limit, unsigned *point);
unsigned lr_encode_scalar(unsigned cp, unsigned point, char bytes[4]);

static inline int decode_byte(unsigned cp, unsigned char byte, lr_wchar_t *unit)
{
    if (!cp || byte < 128) {
        *unit = byte;
        return 1;
    }
    char data = (char)byte;
    return MultiByteToWideChar(cp, 8, &data, 1, unit, 1);
}

#ifdef __cplusplus
}
#endif
#endif
