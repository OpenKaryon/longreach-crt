// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/lconv.h>
#include <longreach/locale.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
OS char *__cdecl native_setlocale(int, const char *);
OS int __cdecl wcrtomb_s(lr_size_t *, char *, lr_size_t, lr_wchar_t, void *);
OS int __cdecl native_snprintf(char *, lr_size_t, const char *, ...);
OS int __stdcall MultiByteToWideChar(unsigned, unsigned long, const char *, int, lr_wchar_t *, int);
OS struct lr_tm *__cdecl _gmtime64(const lr_time64_t *);
OS void *__stdcall TlsGetValue(unsigned long);
extern unsigned long lr_calendar_slot, lr_locale_slot;

struct native_lconv {
    char *decimal_point, *thousands_sep, *grouping;
    char *int_curr_symbol, *currency_symbol, *mon_decimal_point;
    char *mon_thousands_sep, *mon_grouping, *positive_sign, *negative_sign;
    char int_frac_digits, frac_digits;
    char p_cs_precedes, p_sep_by_space, n_cs_precedes, n_sep_by_space;
    char p_sign_posn, n_sign_posn;
};
OS struct native_lconv *__cdecl native_localeconv(void);
OS struct lr_lconv *__cdecl localeconv(void);

static int equal(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static int implicit_conversion(void)
{
    char bytes[4];
    lr_size_t n;
    int state = 0;
    if (!native_setlocale(LR_LC_CTYPE, "Russian_Russia.1251") ||
        wcrtomb_s(&n, bytes, sizeof(bytes), 0x0410, &state) ||
        n != 1 || (unsigned char)bytes[0] != 0xc0)
        return 40;
    if (native_setlocale(LR_LC_CTYPE, "Japanese_Japan.932")) {
        if (wcrtomb_s(&n, bytes, sizeof(bytes), 0x65e5, &state) ||
            n != 2 || (unsigned char)bytes[0] != 0x93 || (unsigned char)bytes[1] != 0xfa)
            return 41;
    } else {
        puts("SKIP native Japanese LC_CTYPE unavailable");
    }
    if (!native_setlocale(LR_LC_CTYPE, "C") ||
        wcrtomb_s(&n, bytes, sizeof(bytes), 'A', &state) || n != 1 || bytes[0] != 'A')
        return 42;
    return 0;
}

static int snapshot(void)
{
    if (!native_setlocale(LR_LC_ALL, "Russian_Russia.1251"))
        return 1;
    if (_configthreadlocale(_ENABLE_PER_THREAD_LOCALE) != _DISABLE_PER_THREAD_LOCALE)
        return 2;
    lr_locale_t locale = _get_current_locale();
    if (!locale)
        return 3;
    char *end;
    double value = _strtod_l("1,5", &end, locale);
    _free_locale(locale);
    if (value != 1.5 || *end)
        return 4;
    if (_strtod_l("1,5", &end, 0) != 1.0 || *end != ',')
        return 5;
    char number[16];
    if (native_snprintf(number, sizeof(number), "%.1f", 1.5) != 3 || !equal(number, "1,5"))
        return 6;
    return 0;
}

static int view(const char *numeric, unsigned numeric_cp,
                const char *monetary, unsigned monetary_cp)
{
#ifndef LR_P3_LCONV
    (void)numeric_cp;
    (void)monetary_cp;
#endif
    if (!native_setlocale(LR_LC_NUMERIC, numeric) ||
        !native_setlocale(LR_LC_MONETARY, monetary))
        return 10;
    const lr_time64_t seconds = 946684800;
    struct lr_tm *calendar = _gmtime64(&seconds);
    if (!calendar)
        return 11;
    struct lr_tm saved = *calendar;
    const struct native_lconv *native = native_localeconv();
    struct lr_lconv *copy = localeconv();
    if (!native || !copy)
        return 12;
    const char *a[10] = {native->decimal_point, native->thousands_sep, native->grouping,
        native->int_curr_symbol, native->currency_symbol, native->mon_decimal_point,
        native->mon_thousands_sep, native->mon_grouping, native->positive_sign, native->negative_sign};
    const char *b[10] = {copy->decimal_point, copy->thousands_sep, copy->grouping,
        copy->int_curr_symbol, copy->currency_symbol, copy->mon_decimal_point,
        copy->mon_thousands_sep, copy->mon_grouping, copy->positive_sign, copy->negative_sign};
    for (unsigned i = 0; i < 10; ++i)
        if (!equal(a[i], b[i]))
            return 13;
    if (native->int_frac_digits != copy->int_frac_digits ||
        native->frac_digits != copy->frac_digits ||
        native->p_cs_precedes != copy->p_cs_precedes ||
        native->p_sep_by_space != copy->p_sep_by_space ||
        native->n_cs_precedes != copy->n_cs_precedes ||
        native->n_sep_by_space != copy->n_sep_by_space ||
        native->p_sign_posn != copy->p_sign_posn ||
        native->n_sign_posn != copy->n_sign_posn)
        return 14;
#ifdef LR_P3_LCONV
    const unsigned index[8] = {0, 1, 3, 4, 5, 6, 8, 9};
    const lr_wchar_t *w[8] = {copy->_W_decimal_point, copy->_W_thousands_sep,
        copy->_W_int_curr_symbol, copy->_W_currency_symbol, copy->_W_mon_decimal_point,
        copy->_W_mon_thousands_sep, copy->_W_positive_sign, copy->_W_negative_sign};
    for (unsigned i = 0; i < 8; ++i) {
        lr_wchar_t expected[64];
        int n = MultiByteToWideChar(i < 2 ? numeric_cp : monetary_cp, 8, b[index[i]], -1, expected, 64);
        if (!n || !w[i] || (__UINTPTR_TYPE__)w[i] % _Alignof(lr_wchar_t))
            return 15;
        for (int j = 0; j < n; ++j)
            if (expected[j] != w[i][j])
                return 16;
    }
    char saved_decimal[16];
    unsigned decimal_length = 0;
    while (copy->decimal_point[decimal_length]) {
        if (decimal_length + 1 == sizeof(saved_decimal)) return 17;
        saved_decimal[decimal_length] = copy->decimal_point[decimal_length];
        ++decimal_length;
    }
    saved_decimal[decimal_length] = 0;
    if (!native_setlocale(LR_LC_ALL, "C") || !equal(copy->decimal_point, saved_decimal))
        return 17;
#endif
    if (calendar->tm_year != saved.tm_year || calendar->tm_mon != saved.tm_mon ||
        calendar->tm_mday != saved.tm_mday || calendar->tm_hour != saved.tm_hour ||
        calendar->tm_min != saved.tm_min || calendar->tm_sec != saved.tm_sec ||
        calendar->tm_wday != saved.tm_wday || calendar->tm_yday != saved.tm_yday ||
        calendar->tm_isdst != saved.tm_isdst)
        return 18;
    unsigned long calendar_slot = lr_calendar_slot, locale_slot = lr_locale_slot;
    if (calendar_slot == ~0UL || locale_slot == ~0UL)
        return 19;
    lr_thread_detach();
    if (TlsGetValue(calendar_slot) || TlsGetValue(locale_slot))
        return 20;
    if (!_gmtime64(&seconds) || !localeconv())
        return 21;
    return 0;
}

static int native_names(int japanese_money)
{
    if (!native_setlocale(LR_LC_ALL, "German_Germany.1252"))
        return 30;
    lr_locale_t unsupported = _get_current_locale();
    if (unsupported) { _free_locale(unsupported); return 31; }
    if (*_errno() != 22)
        return 32;
    if (view("German_Germany.1252", 1252, "German_Germany.1252", 1252) ||
        (japanese_money && view("German_Germany.1252", 1252, "Japanese_Japan.932", 932)))
        return 33;
    /* Start from a supported category if the OS leaves LC_CTYPE untouched. */
    if (!native_setlocale(LR_LC_ALL, "C"))
        return 36;
    const char *utf8 = native_setlocale(LR_LC_ALL, "Russian_Russia.65001");
    if (!utf8) {
        puts("SKIP native UTF-8 locale unavailable");
        return 0;
    }
    /* XP may accept only part of LC_ALL and report a composite name.
       Still exercise the numeric snapshot and the monetary view. */
    if (!native_setlocale(LR_LC_CTYPE, "Russian_Russia.65001"))
        puts("SKIP native UTF-8 LC_CTYPE unavailable");
    lr_locale_t locale = _get_current_locale();
    if (!locale)
        return 34;
    char *end;
    double value = _strtod_l("1,5", &end, locale);
    _free_locale(locale);
    if (value != 1.5 || *end)
        return 35;
    return view("Russian_Russia.65001", 65001, "Russian_Russia.65001", 65001);
}

__declspec(noreturn) void __cdecl native_locale_entry(void)
{
    int current = implicit_conversion();
    if (!current)
        current = snapshot();
    int converted = view("C", 0, "C", 0);
    if (!converted)
        converted = view("Russian_Russia.1251", 1251, "Russian_Russia.1251", 1251);
    if (!converted)
        converted = view("English_United States.1252", 1252, "Russian_Russia.1251", 1251);
    if (!converted)
        converted = view("Russian_Russia.1251", 1251, "German_Germany.1252", 1252);
    /* Check support through the system import, separately from LC_CTYPE.
       Once accepted, both mixed views must succeed including re-selection. */
    int japanese_money = native_setlocale(LR_LC_MONETARY, "Japanese_Japan.932") != 0;
    if (!japanese_money)
        puts("SKIP native Japanese LC_MONETARY unavailable");
    else if (!converted)
        converted = view("English_United States.1252", 1252, "Japanese_Japan.932", 932);
    int names = native_names(japanese_money);
    if (current) puts("Longreach CRT native snapshot failed");
    if (converted) puts("Longreach CRT native lconv view failed");
    if (names) puts("Longreach CRT native locale name boundary failed");
    native_setlocale(LR_LC_ALL, "C");
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!current && !converted && !names && (lr_calendar_slot != ~0UL || lr_locale_slot != ~0UL))
        exit(50);
    if (!current && !converted && !names && puts("Longreach CRT native locale boundary OK") < 0)
        exit(51);
    exit(current ? current : converted ? converted : names);
}
