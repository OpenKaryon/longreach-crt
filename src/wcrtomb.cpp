// SPDX-License-Identifier: MIT
#include <longreach/multibyte.h>
#include "encoding_private.h"
#include "parameter_private.h"

extern "C" __declspec(dllimport) int __cdecl lr_os_wctomb(char *, lr_wchar_t);

extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(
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

extern "C" int __cdecl wcrtomb_s(lr_size_t *written, char *out, lr_size_t capacity,
                      lr_wchar_t unit, lr_mbstate *state)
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
    /* This implicit conversion follows the host's LC_CTYPE, including
       its best-fit rules. The supported Windows encodings are stateless.
       Stage one unit before touching a possibly smaller caller buffer. */
    char bytes[16];
    int count = lr_os_wctomb(bytes, unit);
    if (count <= 0) {
        *_errno() = 42;
        return 42;
    }
    if ((lr_size_t)count > capacity)
        return lr_bad_argument(34);
    for (int i = 0; i < count; ++i)
        out[i] = bytes[i];
    *written = (lr_size_t)count;
    return 0;
}
