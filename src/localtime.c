// SPDX-License-Identifier: MIT
#include "zone_private.h"

_Static_assert(sizeof(struct lr_system_time) == 16, "SYSTEMTIME");
_Static_assert(sizeof(struct lr_zone) == 172, "TIME_ZONE_INFORMATION");

__declspec(dllimport) int *__cdecl _errno(void);
__declspec(dllimport) int __stdcall SystemTimeToTzSpecificLocalTime(
    const struct lr_zone *, const struct lr_system_time *, struct lr_system_time *);

static int year_days(int year)
{
    return 365 + (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
}

static int zone_error(struct lr_tm *result)
{
    if (result)
        *result = (struct lr_tm){-1,-1,-1,-1,-1,-1,-1,-1,-1};
    *_errno() = 22;
    return 22;
}

/* The shift has magnitude below one day. Keep the public UTC input
   bounds while admitting either adjacent day in the local calendar. */
static int shifted_utc(struct lr_tm *out, const lr_time64_t *value, int shift)
{
    if (!shift || !out || !value || *value < 0 || *value > 32535215999LL)
        return _gmtime64_s(out, value);
    lr_time64_t t = *value - shift;
    if (t >= 0 && t <= 32535215999LL)
        return _gmtime64_s(out, &t);
    unsigned clock;
    if (t < 0) {
        *out = (struct lr_tm){0, 0, 0, 31, 11, 69, 3, 364, 0};
        clock = (unsigned)(86400 + t);
    } else {
        *out = (struct lr_tm){0, 0, 0, 1, 0, 1101, 4, 0, 0};
        clock = (unsigned)(t - 32535216000LL);
    }
    out->tm_hour = clock / 3600;
    out->tm_min = clock / 60 % 60;
    out->tm_sec = clock % 60;
    return 0;
}

int lr_zone_convert(struct lr_tm *result, const lr_time64_t *seconds, const struct lr_zone_rule *rule)
{
    const struct lr_zone *zone = &rule->win;
    /* With no transition dates only Bias applies. For seasonal rules
       Windows evaluates whole minutes after the residual second shift. */
    if (!zone->standard.month && !zone->daylight.month &&
        zone->bias > -1440 && zone->bias < 1440)
        return shifted_utc(result, seconds, zone->bias * 60 + rule->seconds);
    if (shifted_utc(result, seconds, rule->seconds))
        return 22;
    struct lr_system_time utc = {
        result->tm_year + 1900, result->tm_mon + 1, result->tm_wday,
        result->tm_mday, result->tm_hour, result->tm_min, result->tm_sec, 0
    }, local;
    if (!SystemTimeToTzSpecificLocalTime(zone, &utc, &local))
        return zone_error(result);

    static const unsigned short begin[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    int ordinal = begin[local.month - 1] + local.day - 1;
    if (local.month > 2 && year_days(local.year) == 366)
        ++ordinal;
    int distance = result->tm_yday - ordinal;
    if (utc.year > local.year)
        distance += year_days(local.year);
    if (utc.year < local.year)
        distance -= year_days(utc.year);
    int bias = (distance * 24 + utc.hour - local.hour) * 60 + utc.minute - local.minute;
    int dst = 0;
    if (zone->daylight.month && zone->standard.month) {
        if (zone->standard_bias == zone->daylight_bias)
            dst = -1;
        else if (bias == zone->bias + zone->daylight_bias)
            dst = 1;
        else if (bias != zone->bias + zone->standard_bias)
            dst = -1;
    }
    *result = (struct lr_tm){local.second, local.minute, local.hour, local.day,
                             local.month - 1, local.year - 1900, local.weekday, ordinal, dst};
    return 0;
}

int __cdecl _localtime64_s(struct lr_tm *result, const lr_time64_t *seconds)
{
    struct lr_zone_rule active;
    lr_zone_snapshot(&active);
    return lr_zone_convert(result, seconds, &active);
}

int __cdecl _localtime32_s(struct lr_tm *result, const lr_time32_t *seconds)
{
    if (!seconds)
        return zone_error(result);
    lr_time64_t wide = *seconds;
    return _localtime64_s(result, &wide);
}
