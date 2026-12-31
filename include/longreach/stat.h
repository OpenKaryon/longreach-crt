// SPDX-License-Identifier: MIT
#ifndef LONGREACH_STAT_H
#define LONGREACH_STAT_H
#include <longreach/files.h>
#include <longreach/metadata_api.h>

#ifdef __cplusplus
extern "C" {
#endif

LR_METADATA_API int __cdecl _stat32(const char *path, struct lr_stat32 *result)
    LR_METADATA_TIME32(_stat);
int __cdecl _wstat32(const lr_wchar_t *path, struct lr_stat32 *result);
LR_METADATA_API int __cdecl _stat32i64(const char *path, struct lr_stat32i64 *result)
    LR_METADATA_TIME32(_stati64);
int __cdecl _wstat32i64(const lr_wchar_t *path, struct lr_stat32i64 *result);
/* MinGW 13 uses imported declarations for all three status calls. */
#ifdef LR_P3_STAT_INDIRECT
#if !defined(__MINGW32__) || LR_FILE_TIME_BITS != 64 || LR_FILE_OFFSET_BITS != 64
#error The P3 status pointer requires GNU time64 and off64
#endif
#define LR_STATUS_API __declspec(dllimport)
#else
#define LR_STATUS_API
#endif
LR_STATUS_API int __cdecl _stat64i32(const char *path, struct lr_stat64i32 *result);
LR_STATUS_API int __cdecl _wstat64i32(const lr_wchar_t *path, struct lr_stat64i32 *result);
LR_METADATA_API int __cdecl _stat64(const char *path, struct lr_stat64 *result);
LR_METADATA_API int __cdecl _wstat64(const lr_wchar_t *path, struct lr_stat64 *result);

LR_METADATA_API long long __cdecl _filelengthi64(int fd);
LR_METADATA_API int __cdecl _fstat32(int fd, struct lr_stat32 *result)
    LR_METADATA_TIME32(_fstat);
int __cdecl _fstat32i64(int fd, struct lr_stat32i64 *result);
LR_STATUS_API int __cdecl _fstat64i32(int fd, struct lr_stat64i32 *result);
#undef LR_STATUS_API
LR_METADATA_API int __cdecl _fstat64(int fd, struct lr_stat64 *result);

#ifdef __cplusplus
}
#endif
#endif
