// SPDX-License-Identifier: MIT
#include <longreach/time.h>

struct win_filetime {
    unsigned long low, high;
};

extern "C" __declspec(dllimport) void __stdcall GetSystemTimeAsFileTime(struct win_filetime *);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

typedef unsigned long long ticks;

/* Both divisors fit in 24 bits. Avoid implicit x86 compiler helper objects. */
static ticks divide(ticks value, unsigned divisor, unsigned *remainder)
{
#ifdef __i386__
    /* Bring down one byte at a time after the high word. The running
       remainder is below 2^24, so the next dividend fits in unsigned. */
    unsigned high = (unsigned)(value >> 32);
    unsigned low = (unsigned)value;
    ticks quotient = high / divisor;
    unsigned rest = high % divisor;
    for (unsigned byte = 0; byte < 4; ++byte) {
        unsigned part = (rest << 8) | (low >> 24);
        quotient = (quotient << 8) | (part / divisor);
        rest = part % divisor;
        low <<= 8;
    }
    *remainder = rest;
    return quotient;
#else
    *remainder = (unsigned)(value % divisor);
    return value / divisor;
#endif
}

extern "C" lr_time64_t __cdecl lr_filetime_to_unix(unsigned long low, unsigned long high)
{
    const ticks epoch = 116444736000000000ULL;
    ticks stamp = ((ticks)high << 32) | low;
    unsigned fraction;
    if (stamp < epoch)
        return -1;
    return (lr_time64_t)divide(stamp - epoch, 10000000U, &fraction);
}

extern "C" lr_time64_t __cdecl _time64(lr_time64_t *destination)
{
    struct win_filetime now;
    GetSystemTimeAsFileTime(&now);
    lr_time64_t seconds = lr_filetime_to_unix(now.low, now.high);
    if (destination)
        *destination = seconds;
    return seconds;
}

extern "C" lr_time32_t __cdecl _time32(lr_time32_t *destination)
{
    lr_time64_t seconds = _time64(0);
    lr_time32_t narrowed = seconds > 2147483647LL ? -1 : (lr_time32_t)seconds;
    if (destination)
        *destination = narrowed;
    return narrowed;
}

static unsigned leap(unsigned year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static unsigned year_start(unsigned year)
{
    unsigned prior = year - 1;
    unsigned leap_days = prior / 4 - prior / 100 + prior / 400;
    return (year - 1970) * 365 + leap_days - (1969 / 4 - 1969 / 100 + 1969 / 400);
}

extern "C" int __cdecl _gmtime64_s(lr_tm *result, const lr_time64_t *seconds)
{
    static const unsigned char lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (!result || !seconds || *seconds < 0 || *seconds > 32535215999LL) {
        if (result)
            *result = lr_tm{-1,-1,-1,-1,-1,-1,-1,-1,-1};
        *_errno() = 22;
        return 22;
    }
    unsigned clock;
    unsigned days = (unsigned)divide((ticks)*seconds, 86400U, &clock);
    result->tm_hour = clock / 3600;
    result->tm_min = clock / 60 % 60;
    result->tm_sec = clock % 60;
    result->tm_wday = (days + 4) % 7;
    /* Ignoring leap days can only overestimate the year. Even at
       3000-12-31 there are fewer than 365 extra days since 1970. */
    unsigned year = 1970 + days / 365;
    unsigned first = year_start(year);
    if (days < first) {
        --year;
        first -= 365 + leap(year);
    }
    days -= first;
    result->tm_year = year - 1900;
    result->tm_yday = days;
    unsigned month = 0;
    for (;;) {
        unsigned length = lengths[month] + (month == 1 && leap(year));
        if (days < length)
            break;
        days -= length;
        ++month;
    }
    result->tm_mon = month;
    result->tm_mday = days + 1;
    result->tm_isdst = 0;
    return 0;
}

extern "C" int __cdecl _gmtime32_s(lr_tm *result, const lr_time32_t *seconds)
{
    if (!seconds)
        return _gmtime64_s(result, 0);
    lr_time64_t wide = *seconds;
    return _gmtime64_s(result, &wide);
}
