// SPDX-License-Identifier: MIT
#include "encoding_private.h"

extern "C" __declspec(dllimport) int __stdcall LCMapStringW(unsigned long, unsigned long,
                                                const lr_wchar_t *, int, lr_wchar_t *, int);
extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned, unsigned long,
                                                      const lr_wchar_t *, int, char *, int,
                                                      const char *, int *);

static lr_wint_t wide_case(lr_wint_t c, const lr_region *region, int upper)
{
    if (c < 128) {
        if (upper)
            return c >= 'a' && c <= 'z' ? c - 32 : c;
        return c >= 'A' && c <= 'Z' ? c + 32 : c;
    }
    const auto unit = static_cast<lr_wchar_t>(c);
    lr_wchar_t mapped;
    if (c != 0xffff && region->lcid &&
        LCMapStringW(region->lcid, upper ? 0x200 : 0x100, &unit, 1, &mapped, 1) == 1)
        return mapped;
    return c;
}

extern "C" lr_wint_t __cdecl _towlower_l(lr_wint_t c, lr_locale_t locale)
{
    return wide_case(c, lr_ctype(locale), 0);
}

extern "C" lr_wint_t __cdecl _towupper_l(lr_wint_t c, lr_locale_t locale)
{
    return wide_case(c, lr_ctype(locale), 1);
}

static int byte_case(int c, lr_locale_t locale, int upper)
{
    const lr_region *region = lr_ctype(locale);
    lr_wchar_t unit;
    if ((unsigned)c > 255 || !decode_byte(region->cp, (unsigned char)c, &unit))
        return c;
    lr_wchar_t mapped = wide_case(unit, region, upper);
    if (mapped == unit)
        return c;
    if (mapped < 128)
        return mapped;
    char byte;
    int substituted = 0;
    if (region->cp != 65001 &&
        WideCharToMultiByte(region->cp, 0x400, &mapped, 1, &byte, 1, 0, &substituted) == 1 &&
        !substituted)
        return (unsigned char)byte;
    return c;
}

extern "C" int __cdecl _tolower_l(int c, lr_locale_t locale)
{
    return byte_case(c, locale, 0);
}

extern "C" int __cdecl _toupper_l(int c, lr_locale_t locale)
{
    return byte_case(c, locale, 1);
}
