// SPDX-License-Identifier: MIT
#include "zone_private.h"

__declspec(dllimport) int *__cdecl _errno(void);

#define END32 2147471999LL
#define END64 32535215999LL

static int whole_periods(int n, int period)
{
    return n / period - (n % period < 0);
}

static int leap_count(int year)
{
    return whole_periods(year, 4) - whole_periods(year, 100) + whole_periods(year, 400);
}

/* Interpret fields as a wall clock before applying a single zone bias.
   Carry months first, then allow arbitrary signed offsets within the year. */
static int wall_seconds(const struct lr_tm *t, lr_time64_t *seconds)
{
    if (!t)
        return 0;
    int month = t->tm_mon % 12;
    if (month < 0)
        month += 12;
    long long year = (long long)t->tm_year + 1900 + whole_periods(t->tm_mon, 12);
    /* Beyond these bounds even INT_MAX days and hours cannot reach the range. */
    if (year < -7000000 || year > 7000000)
        return 0;
    int y = (int)year;
    static const unsigned short begin[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    long long days = (year - 1970) * 365 + leap_count(y - 1) - leap_count(1969);
    days += begin[month] + (long long)t->tm_mday - 1;
    if (month >= 2)
        days += leap_count(y) - leap_count(y - 1);
    if (days < -100000000 || days > 100000000)
        return 0;
    *seconds = (int)days * 86400LL + t->tm_hour * 3600LL + t->tm_min * 60LL + t->tm_sec;
    return 1;
}

static lr_time64_t invalid_time(void)
{
    *_errno() = 22;
    return -1;
}

static lr_time64_t utc(struct lr_tm *t, lr_time64_t maximum)
{
    lr_time64_t value;
    if (!wall_seconds(t, &value) || value < 0 || value > maximum || _gmtime64_s(t, &value))
        return invalid_time();
    return value;
}

lr_time64_t __cdecl _mkgmtime64(struct lr_tm *t)
{
    return utc(t, END64);
}

lr_time32_t __cdecl _mkgmtime32(struct lr_tm *t)
{
    return (lr_time32_t)utc(t, END32);
}

lr_time64_t lr_zone_make(struct lr_tm *t, const struct lr_zone_rule *rule, lr_time64_t maximum)
{
    const struct lr_zone *zone = &rule->win;
    lr_time64_t wall;
    if (!wall_seconds(t, &wall))
        return invalid_time();
    int seasonal = zone->standard.month && zone->daylight.month;
    lr_time64_t base = wall + zone->bias * 60LL + rule->seconds;
    lr_time64_t standard = base + (seasonal ? zone->standard_bias * 60LL : 0);
    lr_time64_t value = standard;
    if (seasonal && t->tm_isdst) {
        lr_time64_t summer = base + zone->daylight_bias * 60LL;
        if (t->tm_isdst > 0) {
            value = summer;
        } else {
            /* Prefer standard time in a fold. In a gap use the standard
               offset, then normalize through the actual transition rule. */
            struct lr_tm probe;
            int normal = standard >= 0 && standard <= maximum &&
                         !lr_zone_convert(&probe, &standard, rule) && !probe.tm_isdst;
            if (!normal && summer >= 0 && summer <= maximum &&
                !lr_zone_convert(&probe, &summer, rule) && probe.tm_isdst > 0)
                value = summer;
        }
    }
    if (value < 0 || value > maximum || lr_zone_convert(t, &value, rule))
        return invalid_time();
    return value;
}

static lr_time64_t local(struct lr_tm *t, lr_time64_t maximum)
{
    struct lr_zone_rule rule;
    lr_zone_snapshot(&rule);
    return lr_zone_make(t, &rule, maximum);
}

lr_time64_t __cdecl _mktime64(struct lr_tm *t)
{
    return local(t, END64);
}

lr_time32_t __cdecl _mktime32(struct lr_tm *t)
{
    return (lr_time32_t)local(t, END32);
}
