// SPDX-License-Identifier: MIT
#ifndef LONGREACH_ZONE_PRIVATE_H
#define LONGREACH_ZONE_PRIVATE_H
#include <longreach/time.h>

#ifdef __cplusplus
extern "C" {
#endif

struct lr_system_time {
    unsigned short year, month, weekday, day, hour, minute, second, milliseconds;
};
struct lr_zone {
    long bias;
    lr_wchar_t standard_name[32];
    struct lr_system_time standard;
    long standard_bias;
    lr_wchar_t daylight_name[32];
    struct lr_system_time daylight;
    long daylight_bias;
};

#ifdef __cplusplus
// The same Win32 layout is used for NLS formatting and zone conversion.
static constexpr lr_system_time lr_system_fields(const lr_tm& t)
{
    using word = unsigned short;
    return {word(t.tm_year + 1900), word(t.tm_mon + 1), word(t.tm_wday),
            word(t.tm_mday), word(t.tm_hour), word(t.tm_min), word(t.tm_sec), 0};
}
#endif

/* Win32 represents offsets in minutes. TZ can include seconds. */
struct lr_zone_rule {
    struct lr_zone win;
    int seconds;
};
void lr_zone_snapshot(struct lr_zone_rule *);

lr_time64_t lr_zone_make(struct lr_tm *, const struct lr_zone_rule *, lr_time64_t maximum);
int lr_zone_convert(struct lr_tm *, const lr_time64_t *, const struct lr_zone_rule *);

#ifdef __cplusplus
}
#endif
#endif
