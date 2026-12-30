// SPDX-License-Identifier: MIT
#ifndef LONGREACH_TIMEZONE_H
#define LONGREACH_TIMEZONE_H
#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

extern long _timezone, _dstbias;
extern int _daylight;
extern char *_tzname[2];

void __cdecl _tzset(void);
void __cdecl tzset(void);
int __cdecl _get_daylight(int *);
int __cdecl _get_timezone(long *);
int __cdecl _get_dstbias(long *);
int __cdecl _get_tzname(lr_size_t *, char *, lr_size_t, int);

#ifdef __cplusplus
}
#endif
#endif
