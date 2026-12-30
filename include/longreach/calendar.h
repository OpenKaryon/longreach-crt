// SPDX-License-Identifier: MIT
#ifndef LONGREACH_CALENDAR_H
#define LONGREACH_CALENDAR_H
#include <longreach/types.h>

typedef int lr_time32_t;
typedef long long lr_time64_t;
struct lr_tm {
    int tm_sec, tm_min, tm_hour, tm_mday, tm_mon;
    int tm_year, tm_wday, tm_yday, tm_isdst;
};

#ifdef __cplusplus
extern "C" {
#endif
lr_time64_t __cdecl lr_filetime_to_unix(unsigned long low, unsigned long high);
#ifdef __cplusplus
}
#endif
#endif
