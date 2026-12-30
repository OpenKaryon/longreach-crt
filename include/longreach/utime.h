// SPDX-License-Identifier: MIT
#ifndef LONGREACH_UTIME_H
#define LONGREACH_UTIME_H
#include <longreach/files.h>
#include <longreach/metadata_api.h>

#ifdef __cplusplus
extern "C" {
#endif

LR_METADATA_API int __cdecl _utime32(const char *name, struct lr_utimbuf32 *times);
int __cdecl _wutime32(const lr_wchar_t *name, struct lr_utimbuf32 *times);
int __cdecl _futime32(int fd, struct lr_utimbuf32 *times);
LR_METADATA_API int __cdecl _utime64(const char *name, struct lr_utimbuf64 *times);
LR_METADATA_API int __cdecl _wutime64(const lr_wchar_t *name, struct lr_utimbuf64 *times);
LR_METADATA_API int __cdecl _futime64(int fd, struct lr_utimbuf64 *times);

#ifdef __cplusplus
}
#endif
#endif
