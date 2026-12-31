// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/locale.h>
#include <longreach/stream.h>
#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int __cdecl iswctype(lr_wint_t, unsigned short);

_Static_assert(sizeof(lr_wint_t) == 2, "GNU wint_t ABI");
_Static_assert(__builtin_types_compatible_p(__typeof__(&_iswctype_l),
    int (__cdecl *)(lr_wint_t, unsigned short, lr_locale_t)), "GNU wctype_t ABI");

int wide_ctype_check(void)
{
    static const char *names[] = {"C", "Russian_Russia.1251", "Japanese_Japan.932"};
    static const lr_wint_t units[] = {0, 9, 32, 'A', 'a', '0', 'F', '!',
                                      0x85, 0xa0, 0xe9, 0x0410, 0x0430, 0x3000, 0x3042, 0xfffe, 0xffff};
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i) {
        lr_locale_t locale = _create_locale(LR_LC_ALL, names[i]);
        if (!locale) return 1;
        int status = 0;
        for (unsigned j = 0; j < sizeof(units) / sizeof(*units); ++j) {
            lr_wint_t c = units[j];
            // No implicit setlocale calls in this process. Compare C with
            // the actual system implementation, independently of LR.
            if (!i && _iswctype_l(c, 0x1ff, locale) != iswctype(c, 0x1ff))
                status = 4;
            if (_iswctype_l(c, LR_ALPHA, locale) != _iswalpha_l(c, locale) ||
                _iswctype_l(c, LR_CONTROL, locale) != _iswcntrl_l(c, locale) ||
                _iswctype_l(c, LR_DIGIT, locale) != _iswdigit_l(c, locale) ||
                _iswctype_l(c, LR_LOWER, locale) != _iswlower_l(c, locale) ||
                _iswctype_l(c, LR_ALPHA | LR_DIGIT | LR_PUNCT | LR_BLANK, locale) != _iswprint_l(c, locale) ||
                _iswctype_l(c, LR_PUNCT, locale) != _iswpunct_l(c, locale) ||
                _iswctype_l(c, LR_SPACE, locale) != _iswspace_l(c, locale) ||
                _iswctype_l(c, LR_UPPER, locale) != _iswupper_l(c, locale) ||
                _iswctype_l(c, LR_HEX, locale) != _iswxdigit_l(c, locale) ||
                _iswctype_l(c, 0, locale))
                status = 2;
        }
        if (!i && (_isctype_l(0xe9, LR_ALPHA, locale) || !_iswalpha_l(0xe9, locale) ||
                   !_iswupper_l(0x410, locale) || !_iswspace_l(0x3000, locale) ||
                   _iswspace_l(0x85, locale))) status = 5;
        if (_iswctype_l(0xffff, 0xffff, locale) ||
            !(_iswctype_l('A', LR_ALPHA, locale) & LR_UPPER) ||
            _iswctype_l('A', LR_DIGIT, locale)) status = 3;
        _free_locale(locale);
        if (status) return status;
    }
    return 0;
}

#ifndef LR_LOCALE_INDIRECT
int wide_ctype_indirect(void);
__declspec(noreturn) void __cdecl wide_ctype_entry(void)
{
    int direct = wide_ctype_check(), indirect = wide_ctype_indirect();
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!direct && !indirect && puts("Longreach CRT wide ctype direct/IAT OK") < 0) exit(10);
    exit(direct ? direct : indirect);
}
#endif
