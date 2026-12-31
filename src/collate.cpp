// SPDX-License-Identifier: MIT
#include "encoding_private.h"
#include "owner.hpp"

extern "C" __declspec(dllimport) int __stdcall CompareStringW(unsigned long, unsigned long,
                                                  const lr_wchar_t *, int,
                                                  const lr_wchar_t *, int);
extern "C" __declspec(dllimport) int __stdcall LCMapStringW(unsigned long, unsigned long,
                                                const lr_wchar_t *, int, lr_wchar_t *, int);
extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

static constexpr int COLLATION_ERROR = 2147483647;
static constexpr unsigned long SORT_KEY = 0x400UL;
using Decoded = Owner<lr_wchar_t, free>;

static lr_wchar_t *decode(const lr_region *region, const char *src)
{
    int size = MultiByteToWideChar(region->cp, 8, src, -1, 0, 0);
    if (!size) {
        *_errno() = 42;
        return 0;
    }
    auto *wide = static_cast<lr_wchar_t *>(malloc((lr_size_t)size * sizeof(lr_wchar_t)));
    if (wide && MultiByteToWideChar(region->cp, 8, src, -1, wide, size) != size) {
        free(wide);
        *_errno() = 42;
        return 0;
    }
    return wide;
}

static int compare(const lr_region *region, const lr_wchar_t *a, const lr_wchar_t *b)
{
    int order = CompareStringW(region->lcid, 0, a, -1, b, -1);
    if (!order) {
        *_errno() = 22;
        return COLLATION_ERROR;
    }
    return order - 2;
}

/* NLS keys are opaque byte vectors, including possible embedded zeroes.
   Two ordered letters per byte preserve lexicographic order and leave
   the string terminator unambiguous in either output width. */
static lr_size_t transform(const lr_region *region, const lr_wchar_t *src,
                           char *bytes, lr_wchar_t *wide, lr_size_t count)
{
    int size = LCMapStringW(region->lcid, SORT_KEY, src, -1, 0, 0);
    if (size <= 0 || size - 1 > COLLATION_ERROR / 2) {
        *_errno() = 22;
        return COLLATION_ERROR;
    }
    lr_size_t length = 2U * (unsigned)(size - 1);
    if (count <= length)
        return length;
    auto *key = static_cast<unsigned char *>(malloc((lr_size_t)size));
    if (!key)
        return COLLATION_ERROR;
    if (LCMapStringW(region->lcid, SORT_KEY, src, -1, (lr_wchar_t *)key, size) != size) {
        free(key);
        *_errno() = 22;
        return COLLATION_ERROR;
    }
    for (lr_size_t i = 0; i < length; ++i) {
        unsigned nibble = (i & 1) ? key[i / 2] & 15 : key[i / 2] >> 4;
        if (wide)
            wide[i] = (lr_wchar_t)('A' + nibble);
        else
            bytes[i] = (char)('A' + nibble);
    }
    if (wide)
        wide[length] = 0;
    else
        bytes[length] = 0;
    free(key);
    return length;
}

extern "C" int __cdecl _strcoll_l(const char *a, const char *b, lr_locale_t locale)
{
    const lr_region *region = lr_category(locale, LR_LC_COLLATE);
    if (region->lcid) {
        Decoded left(decode(region, a));
        if (!left.get())
            return COLLATION_ERROR;
        Decoded right(decode(region, b));
        return right.get() ? compare(region, left.get(), right.get()) : COLLATION_ERROR;
    }
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

extern "C" int __cdecl _wcscoll_l(const lr_wchar_t *a, const lr_wchar_t *b, lr_locale_t locale)
{
    const lr_region *region = lr_category(locale, LR_LC_COLLATE);
    if (region->lcid)
        return compare(region, a, b);
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a - *b;
}

template<class Unit>
static lr_size_t identity_key(Unit *dst, const Unit *src, lr_size_t count)
{
    lr_size_t length = 0;
    while (src[length])
        ++length;
    if (length < count)
        for (lr_size_t i = 0; i <= length; ++i)
            dst[i] = src[i];
    return length;
}

extern "C" lr_size_t __cdecl _strxfrm_l(char *dst, const char *src, lr_size_t count, lr_locale_t locale)
{
    const lr_region *region = lr_category(locale, LR_LC_COLLATE);
    if (region->lcid) {
        Decoded input(decode(region, src));
        return input.get() ? transform(region, input.get(), dst, nullptr, count) : COLLATION_ERROR;
    }
    return identity_key(dst, src, count);
}

extern "C" lr_size_t __cdecl _wcsxfrm_l(lr_wchar_t *dst, const lr_wchar_t *src, lr_size_t count,
                             lr_locale_t locale)
{
    const lr_region *region = lr_category(locale, LR_LC_COLLATE);
    if (region->lcid)
        return transform(region, src, 0, dst, count);
    return identity_key(dst, src, count);
}
