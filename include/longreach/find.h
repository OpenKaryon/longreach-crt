// SPDX-License-Identifier: MIT
#ifndef LONGREACH_FIND_H
#define LONGREACH_FIND_H
#include <longreach/files.h>
#include <longreach/metadata_api.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef __INTPTR_TYPE__ lr_search;
LR_METADATA_API int __cdecl _findclose(lr_search handle);

LR_METADATA_API lr_search __cdecl _findfirst32(const char *pattern, struct lr_finddata32 *out)
    LR_METADATA_TIME32(_findfirst);
LR_METADATA_API int __cdecl _findnext32(lr_search handle, struct lr_finddata32 *out)
    LR_METADATA_TIME32(_findnext);

/* Six additional pointers belong to the tagged GNU time32 file
   archive. Keep the untagged, time64 and MSVC declarations direct. */
#ifdef LR_GNU_FIND_INDIRECT
#include <longreach/file_contract.h>
#if !defined(LR_METADATA_INDIRECT) || LR_FILE_TIME_BITS != 32
#error GNU file search pointers require LR_METADATA_INDIRECT and GNU time32
#endif
#define LR_FIND_API __declspec(dllimport)
#define LR_FIND_LABEL(name) LR_METADATA_TIME32(name)
#else
#define LR_FIND_API
#define LR_FIND_LABEL(name)
#endif

LR_FIND_API lr_search __cdecl _wfindfirst32(const lr_wchar_t *pattern, struct lr_wfinddata32 *out)
    LR_FIND_LABEL(_wfindfirst);
LR_FIND_API int __cdecl _wfindnext32(lr_search handle, struct lr_wfinddata32 *out)
    LR_FIND_LABEL(_wfindnext);
LR_FIND_API lr_search __cdecl _findfirst32i64(const char *pattern, struct lr_finddata32i64 *out);
LR_FIND_API int __cdecl _findnext32i64(lr_search handle, struct lr_finddata32i64 *out);
LR_FIND_API lr_search __cdecl _wfindfirst32i64(const lr_wchar_t *pattern, struct lr_wfinddata32i64 *out)
    LR_FIND_LABEL(_wfindfirsti64);
LR_FIND_API int __cdecl _wfindnext32i64(lr_search handle, struct lr_wfinddata32i64 *out)
    LR_FIND_LABEL(_wfindnexti64);

#undef LR_FIND_API
#undef LR_FIND_LABEL

lr_search __cdecl _findfirst64i32(const char *pattern, struct lr_finddata64i32 *out);
int __cdecl _findnext64i32(lr_search handle, struct lr_finddata64i32 *out);
lr_search __cdecl _wfindfirst64i32(const lr_wchar_t *pattern, struct lr_wfinddata64i32 *out);
int __cdecl _wfindnext64i32(lr_search handle, struct lr_wfinddata64i32 *out);
LR_METADATA_API lr_search __cdecl _findfirst64(const char *pattern, struct lr_finddata64 *out);
LR_METADATA_API int __cdecl _findnext64(lr_search handle, struct lr_finddata64 *out);
LR_METADATA_API lr_search __cdecl _wfindfirst64(const lr_wchar_t *pattern, struct lr_wfinddata64 *out);
LR_METADATA_API int __cdecl _wfindnext64(lr_search handle, struct lr_wfinddata64 *out);

#ifdef __cplusplus
}
#endif
#endif
