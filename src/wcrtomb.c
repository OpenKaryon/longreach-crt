// SPDX-License-Identifier: MIT
#include <longreach/multibyte.h>
#include "encoding_private.h"
#include "parameter_private.h"

__declspec(dllimport) int __stdcall WideCharToMultiByte(
    unsigned, unsigned long, const lr_wchar_t *, int, char *, int, const char *, int *);

unsigned lr_encode_scalar(unsigned cp, unsigned point, char bytes[4])
{
    if (!cp || point < 128) {
        if (point > 255)
            return 0;
        bytes[0] = (char)point;
        return 1;
    }
    if (point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff))
        return 0;
    if (cp == 65001) {
        unsigned n = point < 0x800 ? 2 : point < 0x10000 ? 3 : 4;
        for (unsigned i = n - 1; i; --i) {
            bytes[i] = (char)(0x80 | (point & 63));
            point >>= 6;
        }
        bytes[0] = (char)((n == 2 ? 0xc0 : n == 3 ? 0xe0 : 0xf0) | point);
        return n;
    }
    if (point > 0xffff)
        return 0;
    lr_wchar_t unit = (lr_wchar_t)point;
    int substituted = 0;
    int n = WideCharToMultiByte(cp, 0x400, &unit, 1, bytes, 4, 0, &substituted);
    return substituted ? 0 : (unsigned)n;
}

int __cdecl wcrtomb_s(lr_size_t *written, char *out, lr_size_t capacity,
                      lr_wchar_t unit, struct lr_mbstate *state)
{
    (void)state;
    if (!written)
        return lr_bad_argument(22);
    *written = (lr_size_t)-1;
    if (!out) {
        if (capacity)
            return lr_bad_argument(22);
        *written = 1;
        return 0;
    }
    unsigned cp = lr_current_ctype()->cp;
    char bytes[4];
    unsigned count = lr_encode_scalar(cp, unit, bytes);
    if (!count) {
        *_errno() = 42;
        return 42;
    }
    if ((lr_size_t)count > capacity)
        return lr_bad_argument(34);
    for (unsigned i = 0; i < count; ++i)
        out[i] = bytes[i];
    *written = (lr_size_t)count;
    return 0;
}
