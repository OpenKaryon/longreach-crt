// SPDX-License-Identifier: MIT
/* Compile only against the installed header in both C and C++ modes. */
#include <longreach/locale.h>

// The wide constructor is direct even for the indirect predicate surface.
lr_locale_t wide_constructor(void)
{
    return _wcreate_locale(LR_LC_ALL, L"C");
}

int locale_header_probe(lr_locale_t locale)
{
    char bytes[8];
    lr_wchar_t units[8];
    int number;
    return _strcoll_l("a", "b", locale) + _wcscoll_l(L"a", L"b", locale) +
           (int)_strxfrm_l(bytes, "a", 8, locale) +
           (int)_wcsxfrm_l(units, L"a", 8, locale) +
           _sscanf_l("1", "%d", locale, &number) +
           _iswctype_l(L'A', LR_ALPHA, locale);
}
