// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/locale.h>
#include <longreach/h5.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
OS int __stdcall SetEnvironmentVariableW(const lr_wchar_t *, const lr_wchar_t *);
OS struct lr_tm *__cdecl _localtime32(const lr_time32_t *);
OS struct lr_tm *__cdecl _localtime64(const lr_time64_t *);
OS lr_time32_t __cdecl _mktime32(struct lr_tm *);
OS lr_time64_t __cdecl _mktime64(struct lr_tm *);
OS lr_time32_t __cdecl _mkgmtime32(struct lr_tm *);
OS lr_time64_t __cdecl _mkgmtime64(struct lr_tm *);
OS char *__cdecl asctime(const struct lr_tm *);
OS char *__cdecl _ctime32(const lr_time32_t *);
OS char *__cdecl _ctime64(const lr_time64_t *);

static int matches(const char *text, const char *expected)
{
    if (!text) return 0;
    while (*expected)
        if (*text++ != *expected++) return 0;
    return !*text;
}

static int time32_boundary(void)
{
    // localtime32 accepts the full positive time32 range. The documented
    // mktime32 conversion ceiling is earlier, at 2038-01-18 23:59:59 UTC.
    const lr_time32_t samples[] = {2147471999, 2147472000, 2147483647};
    const lr_wchar_t *zones[] = {L"UTC", L"PST8"};
    for (unsigned z = 0; z < 2; ++z) {
        if (!SetEnvironmentVariableW(L"TZ", zones[z])) return 60;
        for (unsigned i = 0; i < 3; ++i) {
            struct lr_tm *p = _localtime32(&samples[i]);
            if (!p) return 61;
            struct lr_tm t = *p;
            if (_mktime64(&t) != samples[i]) return 62;
            t = *p;
            *_errno() = 0;
            if (_mktime32(&t) != (i ? -1 : samples[i]) || (i && *_errno() != 22))
                return 63;
        }
    }
    return 0;
}

static int calendar(void)
{
    const lr_time32_t epoch32 = 0;
    const lr_time64_t epoch64 = 0;
    const char *epoch = "Thu Jan  1 00:00:00 1970\n";
    const lr_wchar_t *const utc[] = {L"UTC", L"UTC0", L"GMT"};
    /* This process owns its environment and exits immediately after the test. */
    for (unsigned i = 0; i < sizeof(utc) / sizeof(*utc); ++i) {
        if (!SetEnvironmentVariableW(L"TZ", utc[i])) return 1;
        struct lr_tm *t = _localtime32(&epoch32);
        if (!t || !matches(asctime(t), epoch) || !matches(_ctime32(&epoch32), epoch) ||
            !matches(_ctime64(&epoch64), epoch)) return 2;
        struct lr_tm leap = {0, 0, 0, 29, 1, 100, 0, 0, -1};
        if (_mkgmtime32(&leap) != 951782400 || leap.tm_yday != 59 || leap.tm_wday != 2 ||
            _mkgmtime64(&leap) != 951782400 || _mktime32(&leap) != 951782400 ||
            _mktime64(&leap) != 951782400) return 3;
    }
    if (!SetEnvironmentVariableW(L"TZ", L"PST8")) return 4;
    struct lr_tm *west = _localtime64(&epoch64);
    if (!west || !matches(asctime(west), "Wed Dec 31 16:00:00 1969\n") ||
        _mktime64(west) != 0) return 5;

    static const struct {
        const lr_wchar_t *tz;
        int winter, summer, minute, second, daylight;
    } zones[] = {
        {L"EST5EDT,M3.2.0,M11.1.0", 7, 8, 0, 0, 1},
        {L"EST5EDT4", 7, 8, 0, 0, 1}, {L"CET-1CEST", 13, 14, 0, 0, 1},
        {L"XXX-5:30", 17, 17, 30, 0, 0}, {L"XXX-5:30:12", 17, 17, 30, 12, 0},
        {L"XXX3:15", 8, 8, 45, 0, 0}
    };
    const lr_time64_t noon[] = {1704110400, 1719835200}; /* January and July 2024 */
    for (unsigned i = 0; i < sizeof(zones) / sizeof(*zones); ++i) {
        if (!SetEnvironmentVariableW(L"TZ", zones[i].tz)) return 51;
        for (int j = 0; j < 2; ++j) {
            struct lr_tm *t = _localtime64(&noon[j]);
            if (!t || t->tm_hour != (j ? zones[i].summer : zones[i].winter) ||
                t->tm_min != zones[i].minute || t->tm_sec != zones[i].second ||
                t->tm_isdst != (j && zones[i].daylight)) return 52 + (int)i;
            struct lr_tm copy = *t;
            if (_mktime64(&copy) != noon[j] || _mktime32(&copy) != noon[j]) return 59;
        }
    }
    if (!SetEnvironmentVariableW(L"TZ", L"PST8PDT")) return 6;
    static const struct {
        lr_time64_t seconds;
        int month, day, hour, minute, second, dst;
    } cases[] = {
        {1710064799, 2, 10, 1, 59, 59, 0}, {1710064800, 2, 10, 3, 0, 0, 1},
        {1730622600, 10, 3, 1, 30, 0, 1}, {1730626200, 10, 3, 1, 30, 0, 0}
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        struct lr_tm *t = _localtime64(&cases[i].seconds);
        if (!t || t->tm_year != 124 || t->tm_mon != cases[i].month ||
            t->tm_mday != cases[i].day || t->tm_hour != cases[i].hour ||
            t->tm_min != cases[i].minute || t->tm_sec != cases[i].second ||
            t->tm_isdst != cases[i].dst) return 10 + (int)i;
        struct lr_tm copy = *t;
        if (_mktime32(&copy) != cases[i].seconds ||
            _mktime64(&copy) != cases[i].seconds) return 20 + (int)i;
    }
    struct lr_tm summer = {0, 0, 3, 10, 2, 124, 0, 0, -1};
    if (_mktime64(&summer) != 1710064800 || summer.tm_isdst != 1) return 24;
    return 0;
}

static int ordering(lr_locale_t loc)
{
    char a[128], b[128];
    lr_wchar_t wa[128], wb[128];
    if (_strcoll_l("abc", "abd", loc) >= 0 || _wcscoll_l(L"abc", L"abd", loc) >= 0 ||
        _strcoll_l("abc", "abc", loc) || _wcscoll_l(L"abc", L"abc", loc)) return 30;
    lr_size_t n = _strxfrm_l(a, "abc", 128, loc);
    lr_size_t m = _wcsxfrm_l(wa, L"abc", 128, loc);
    if (!n || n >= 128 || !m || m >= 128 || a[n] || wa[m] ||
        _strxfrm_l(0, "abc", 0, loc) != n || _wcsxfrm_l(0, L"abc", 0, loc) != m ||
        _strxfrm_l(b, "abd", 128, loc) >= 128 ||
        _wcsxfrm_l(wb, L"abd", 128, loc) >= 128) return 31;
    unsigned i = 0;
    while (i < n && a[i] == b[i]) ++i;
    if ((unsigned char)a[i] >= (unsigned char)b[i]) return 32;
    i = 0;
    while (i < m && wa[i] == wb[i]) ++i;
    if (wa[i] >= wb[i]) return 33;
    return 0;
}

static int conversions(void)
{
    const char *const names[] = {"C", "en-US.1252", "ru-RU.1251"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i) {
        lr_locale_t loc = _create_locale(LR_LC_ALL, names[i]);
        if (!loc) return 40;
        int result = ordering(loc);
        char *end = 0;
        if (!result && (_strtoi64_l("-0x100000001!", &end, 0, loc) != -4294967297LL ||
                        !end || *end != '!')) result = 41;
        if (!result && (_strtoui64_l("18446744073709551615x", &end, 10, loc) !=
                        ~0ULL || !end || *end != 'x')) result = 42;
        lr_wchar_t letter = 0;
        if (!result && (_tolower_l('Z', loc) != 'z' || _towupper_l('a', loc) != 'A' ||
                        _mbtowc_l(&letter, "A", 1, loc) != 1 || letter != 'A')) result = 43;
        if (!result && i == 2 && (_tolower_l(0xc0, loc) != 0xe0 ||
                                  _towupper_l(0x430, loc) != 0x410 ||
                                  _mbtowc_l(&letter, "\xc0", 1, loc) != 1 ||
                                  letter != 0x410)) result = 44;
        _free_locale(loc);
        if (result) return result;
    }
    return 0;
}

__declspec(noreturn) void __cdecl calendar_locale_entry(void)
{
    int result = calendar();
    if (!result) result = time32_boundary();
    if (!result) result = conversions();
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!result && puts("Longreach CRT calendar and locale OK") < 0) result = 50;
    exit(result);
}
