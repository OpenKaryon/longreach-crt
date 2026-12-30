// SPDX-License-Identifier: MIT
#ifndef LONGREACH_TIME_H
#define LONGREACH_TIME_H
#include <longreach/calendar.h>
#include <longreach/metadata_api.h>

#ifdef __cplusplus
extern "C" {
#endif

LR_METADATA_API lr_size_t __cdecl strftime(char *, lr_size_t, const char *, const struct lr_tm *);
LR_METADATA_API lr_size_t __cdecl wcsftime(lr_wchar_t *, lr_size_t, const lr_wchar_t *, const struct lr_tm *);

LR_METADATA_API double __cdecl _difftime32(lr_time32_t end, lr_time32_t start);
LR_METADATA_API double __cdecl _difftime64(lr_time64_t end, lr_time64_t start);
LR_METADATA_API lr_time32_t __cdecl _mkgmtime32(struct lr_tm *calendar);
LR_METADATA_API lr_time64_t __cdecl _mkgmtime64(struct lr_tm *calendar);
LR_METADATA_API lr_time32_t __cdecl _mktime32(struct lr_tm *calendar);
LR_METADATA_API lr_time64_t __cdecl _mktime64(struct lr_tm *calendar);
LR_METADATA_API lr_time32_t __cdecl _time32(lr_time32_t *destination);
LR_METADATA_API lr_time64_t __cdecl _time64(lr_time64_t *destination);
LR_METADATA_API int __cdecl _gmtime32_s(struct lr_tm *result, const lr_time32_t *seconds);
LR_METADATA_API int __cdecl _gmtime64_s(struct lr_tm *result, const lr_time64_t *seconds);
LR_METADATA_API int __cdecl _localtime32_s(struct lr_tm *result, const lr_time32_t *seconds);
LR_METADATA_API int __cdecl _localtime64_s(struct lr_tm *result, const lr_time64_t *seconds);
LR_METADATA_API struct lr_tm *__cdecl _gmtime32(const lr_time32_t *seconds);
LR_METADATA_API struct lr_tm *__cdecl _gmtime64(const lr_time64_t *seconds);
LR_METADATA_API struct lr_tm *__cdecl _localtime32(const lr_time32_t *seconds);
LR_METADATA_API struct lr_tm *__cdecl _localtime64(const lr_time64_t *seconds);

LR_METADATA_API char *__cdecl asctime(const struct lr_tm *);
LR_METADATA_API lr_wchar_t *__cdecl _wasctime(const struct lr_tm *);
LR_METADATA_API int __cdecl asctime_s(char *, lr_size_t, const struct lr_tm *);
LR_METADATA_API int __cdecl _wasctime_s(lr_wchar_t *, lr_size_t, const struct lr_tm *);
LR_METADATA_API char *__cdecl _ctime32(const lr_time32_t *);
LR_METADATA_API lr_wchar_t *__cdecl _wctime32(const lr_time32_t *);
LR_METADATA_API int __cdecl _ctime32_s(char *, lr_size_t, const lr_time32_t *);
LR_METADATA_API int __cdecl _wctime32_s(lr_wchar_t *, lr_size_t, const lr_time32_t *);
LR_METADATA_API char *__cdecl _ctime64(const lr_time64_t *);
LR_METADATA_API lr_wchar_t *__cdecl _wctime64(const lr_time64_t *);
LR_METADATA_API int __cdecl _ctime64_s(char *, lr_size_t, const lr_time64_t *);
LR_METADATA_API int __cdecl _wctime64_s(lr_wchar_t *, lr_size_t, const lr_time64_t *);

#ifdef __cplusplus
}
#endif
#endif
