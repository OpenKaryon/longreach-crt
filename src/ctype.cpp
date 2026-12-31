// SPDX-License-Identifier: MIT
#include "encoding_private.h"

extern "C" __declspec(dllimport) int __stdcall GetStringTypeW(unsigned long, const lr_wchar_t *, int,
                                                  unsigned short *);

extern "C" __declspec(dllimport) int __cdecl iswctype(lr_wint_t, unsigned short);

static int classify(unsigned c, const lr_region *region)
{
    if (c >= 128 && region->cp && c != 0xffff) {
        lr_wchar_t unit = (lr_wchar_t)c;
        unsigned short flags;
        return GetStringTypeW(1, &unit, 1, &flags) ? flags & 0x1ff : 0;
    }
    int mask = 0;
    if (c >= 'A' && c <= 'Z')
        mask |= LR_UPPER | 0x100;
    if (c >= 'a' && c <= 'z')
        mask |= LR_LOWER | 0x100;
    if (c >= '0' && c <= '9')
        mask |= LR_DIGIT;
    if ((mask & LR_DIGIT) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))
        mask |= LR_HEX;
    if (c < 32 || c == 127)
        mask |= LR_CONTROL;
    if (c == ' ' || (c >= 9 && c <= 13))
        mask |= LR_SPACE;
    if (c == ' ')
        mask |= LR_BLANK;
    if (c > 32 && c < 127 && !(mask & (LR_ALPHA | LR_DIGIT)))
        mask |= LR_PUNCT;
    return mask;
}

int lr_wide_properties(lr_wint_t c, lr_locale_t locale)
{
    const lr_region *region = lr_ctype(locale);
    // Wide C input is already UTF-16. The system wide table differs
    // from NLS even for U+0085. No LR handle crosses the CRT boundary.
    if (!region->cp)
        return iswctype(c, 0x1ff);
    return classify(c, region);
}

extern "C" int __cdecl _isctype_l(int c, int mask, lr_locale_t locale)
{
    const lr_region *region = lr_ctype(locale);
    lr_wchar_t unit;
    if ((unsigned)c > 255 || !decode_byte(region->cp, (unsigned char)c, &unit))
        return 0;
    return classify(unit, region) & mask;
}

extern "C" int __cdecl _iswctype_l(lr_wint_t c, unsigned short mask, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & mask;
}

extern "C" int __cdecl _iswalpha_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_ALPHA;
}

extern "C" int __cdecl _iswcntrl_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_CONTROL;
}

extern "C" int __cdecl _iswdigit_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_DIGIT;
}

extern "C" int __cdecl _iswlower_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_LOWER;
}

extern "C" int __cdecl _iswprint_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & (LR_ALPHA | LR_DIGIT | LR_PUNCT | LR_BLANK);
}

extern "C" int __cdecl _iswpunct_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_PUNCT;
}

extern "C" int __cdecl _iswspace_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_SPACE;
}

extern "C" int __cdecl _iswupper_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_UPPER;
}

extern "C" int __cdecl _iswxdigit_l(lr_wint_t c, lr_locale_t locale)
{
    return lr_wide_properties(c, locale) & LR_HEX;
}
