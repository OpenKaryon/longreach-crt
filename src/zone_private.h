// SPDX-License-Identifier: MIT
#ifndef LONGREACH_ZONE_PRIVATE_H
#define LONGREACH_ZONE_PRIVATE_H
#include <longreach/time.h>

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

/* Win32 represents offsets in minutes. TZ can include seconds. */
struct lr_zone_rule {
    struct lr_zone win;
    int seconds;
};
void lr_zone_snapshot(struct lr_zone_rule *);

lr_time64_t lr_zone_make(struct lr_tm *, const struct lr_zone_rule *, lr_time64_t maximum);
int lr_zone_convert(struct lr_tm *, const lr_time64_t *, const struct lr_zone_rule *);
#endif
