// SPDX-License-Identifier: MIT
#include <longreach/base.h>
#include "calendar_private.h"

extern "C" __declspec(dllimport) int *__cdecl _errno(void);

static int bad_text(void)
{
    _invalid_parameter_handler fn = _get_invalid_parameter_handler();
    if (fn)
        fn(0, 0, 0, 0, 0);
    *_errno() = 22;
    return 22;
}

static void pair(char *out, int n)
{
    out[0] = (char)('0' + n / 10);
    out[1] = (char)('0' + n % 10);
}

extern "C" int __cdecl asctime_s(char *out, lr_size_t count, const lr_tm *t)
{
    static const char days[] = "SunMonTueWedThuFriSat";
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    if (!out || !count)
        return bad_text();
    out[0] = 0;
    if (count < 26 || !t || (unsigned)t->tm_year > 8099 || (unsigned)t->tm_mon > 11 ||
        t->tm_mday < 1 || t->tm_mday > 31 || (unsigned)t->tm_wday > 6 ||
        (unsigned)t->tm_hour > 23 || (unsigned)t->tm_min > 59 || (unsigned)t->tm_sec > 60)
        return bad_text();
    for (int i = 0; i < 3; ++i) {
        out[i] = days[t->tm_wday * 3 + i];
        out[i + 4] = months[t->tm_mon * 3 + i];
    }
    out[3] = out[7] = out[10] = out[19] = ' ';
    pair(out + 8, t->tm_mday);
    if (t->tm_mday < 10)
        out[8] = ' ';
    pair(out + 11, t->tm_hour);
    out[13] = out[16] = ':';
    pair(out + 14, t->tm_min);
    pair(out + 17, t->tm_sec);
    pair(out + 20, (t->tm_year + 1900) / 100);
    pair(out + 22, t->tm_year % 100);
    out[24] = '\n';
    out[25] = 0;
    return 0;
}

extern "C" int __cdecl _wasctime_s(lr_wchar_t *out, lr_size_t count, const lr_tm *t)
{
    if (!out || !count)
        return bad_text();
    out[0] = 0;
    if (count < 26)
        return bad_text();
    char text[26];
    int rc = asctime_s(text, 26, t);
    if (!rc)
        for (unsigned i = 0; i < 26; ++i)
            out[i] = (lr_wchar_t)text[i];
    return rc;
}

extern "C" char *__cdecl asctime(const lr_tm *t)
{
    lr_calendar_data *state = lr_thread_calendar();
    return state && !asctime_s(state->text, 26, t) ? state->text : 0;
}

extern "C" lr_wchar_t *__cdecl _wasctime(const lr_tm *t)
{
    lr_calendar_data *state = lr_thread_calendar();
    return state && !_wasctime_s(state->wide, 26, t) ? state->wide : 0;
}

extern "C" char *__cdecl _ctime32(const lr_time32_t *value)
{
    lr_tm *local = _localtime32(value);
    return local ? asctime(local) : 0;
}

extern "C" lr_wchar_t *__cdecl _wctime32(const lr_time32_t *value)
{
    lr_tm *local = _localtime32(value);
    return local ? _wasctime(local) : 0;
}

extern "C" int __cdecl _ctime32_s(char *out, lr_size_t count, const lr_time32_t *value)
{
    lr_tm local;
    if (_localtime32_s(&local, value)) {
        if (out && count)
            out[0] = 0;
        return 22;
    }
    return asctime_s(out, count, &local);
}

extern "C" int __cdecl _wctime32_s(lr_wchar_t *out, lr_size_t count, const lr_time32_t *value)
{
    lr_tm local;
    if (_localtime32_s(&local, value)) {
        if (out && count)
            out[0] = 0;
        return 22;
    }
    return _wasctime_s(out, count, &local);
}

extern "C" char *__cdecl _ctime64(const lr_time64_t *value)
{
    lr_tm *local = _localtime64(value);
    return local ? asctime(local) : 0;
}

extern "C" lr_wchar_t *__cdecl _wctime64(const lr_time64_t *value)
{
    lr_tm *local = _localtime64(value);
    return local ? _wasctime(local) : 0;
}

extern "C" int __cdecl _ctime64_s(char *out, lr_size_t count, const lr_time64_t *value)
{
    lr_tm local;
    if (_localtime64_s(&local, value)) {
        if (out && count)
            out[0] = 0;
        return 22;
    }
    return asctime_s(out, count, &local);
}

extern "C" int __cdecl _wctime64_s(lr_wchar_t *out, lr_size_t count, const lr_time64_t *value)
{
    lr_tm local;
    if (_localtime64_s(&local, value)) {
        if (out && count)
            out[0] = 0;
        return 22;
    }
    return _wasctime_s(out, count, &local);
}
