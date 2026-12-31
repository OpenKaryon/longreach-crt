// SPDX-License-Identifier: MIT
#include "encoding_private.h"

extern "C" __declspec(dllimport) int __stdcall IsDBCSLeadByteEx(unsigned, unsigned char);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

unsigned lr_decode_scalar(unsigned cp, const char *src, lr_size_t limit, unsigned *point)
{
    if (!limit)
        return 0;
    unsigned first = (unsigned char)*src;
    if (!cp || first < 128) {
        *point = first;
        return 1;
    }
    if (cp == 65001) {
        if (first < 0xc2 || first > 0xf4)
            return 0;
        unsigned n = first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
        if (limit < n)
            return 0;
        unsigned value = first & (0x7fU >> n);
        for (unsigned i = 1; i < n; ++i) {
            unsigned next = (unsigned char)src[i];
            if ((next & 0xc0) != 0x80)
                return 0;
            value = (value << 6) | (next & 63);
        }
        if ((n == 3 && value < 0x800) || (n == 4 && value < 0x10000) ||
            value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
            return 0;
        *point = value;
        return n;
    }
    unsigned n = cp == 932 && IsDBCSLeadByteEx(cp, (unsigned char)first) ? 2 : 1;
    lr_wchar_t unit;
    if (limit < n || (n == 2 && !src[1]) ||
        MultiByteToWideChar(cp, 8, src, (int)n, &unit, 1) != 1)
        return 0;
    *point = unit;
    return n;
}

extern "C" int __cdecl _mbtowc_l(lr_wchar_t *out, const char *src, lr_size_t count, lr_locale_t locale)
{
    if (!src || !count)
        return 0;
    unsigned point;
    unsigned n = lr_decode_scalar(lr_ctype(locale)->cp, src, count, &point);
    if (!n || point > 0xffff) {
        *_errno() = 42; /* EILSEQ */
        return -1;
    }
    if (out)
        *out = (lr_wchar_t)point;
    return point ? (int)n : 0;
}
