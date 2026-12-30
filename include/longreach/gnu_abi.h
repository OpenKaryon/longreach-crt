// SPDX-License-Identifier: MIT
#ifndef LONGREACH_GNU_ABI_H
#define LONGREACH_GNU_ABI_H
/* Include after the client's feature macros and MinGW file declarations.
   No SDK headers are added by Longreach. */
#include <longreach/files.h>

#ifndef LR_FILE_TIME_BITS
#ifdef _USE_32BIT_TIME_T
#define LR_FILE_TIME_BITS 32
#else
#define LR_FILE_TIME_BITS 64
#endif
#endif
#ifndef LR_FILE_OFFSET_BITS
#if defined(_FILE_OFFSET_BITS) && _FILE_OFFSET_BITS == 64
#define LR_FILE_OFFSET_BITS 64
#else
#define LR_FILE_OFFSET_BITS 32
#endif
#endif

#include <longreach/file_contract.h>

#ifdef __cplusplus
#define LR_FILE_CHECK(expr) static_assert(expr, #expr)
#else
#define LR_FILE_CHECK(expr) _Static_assert(expr, #expr)
#endif
#define LR_FILE_LAYOUT(a, b) \
    LR_FILE_CHECK(sizeof(struct a) == sizeof(struct b)); \
    LR_FILE_CHECK(__alignof__(struct a) == __alignof__(struct b))
#define LR_FILE_MEMBER(a, b, field) \
    LR_FILE_CHECK(__builtin_offsetof(struct a, field) == __builtin_offsetof(struct b, field)); \
    LR_FILE_CHECK(sizeof(((struct a *)0)->field) == sizeof(((struct b *)0)->field))
#define LR_FILE_STATUS(a, b) \
    LR_FILE_LAYOUT(a, b); \
    LR_FILE_MEMBER(a, b, st_dev); LR_FILE_MEMBER(a, b, st_ino); \
    LR_FILE_MEMBER(a, b, st_mode); LR_FILE_MEMBER(a, b, st_nlink); \
    LR_FILE_MEMBER(a, b, st_uid); LR_FILE_MEMBER(a, b, st_gid); \
    LR_FILE_MEMBER(a, b, st_rdev); LR_FILE_MEMBER(a, b, st_size); \
    LR_FILE_MEMBER(a, b, st_atime); LR_FILE_MEMBER(a, b, st_mtime); \
    LR_FILE_MEMBER(a, b, st_ctime)
#define LR_FILE_SEARCH(a, b) \
    LR_FILE_LAYOUT(a, b); LR_FILE_MEMBER(a, b, attrib); \
    LR_FILE_MEMBER(a, b, time_create); LR_FILE_MEMBER(a, b, time_access); \
    LR_FILE_MEMBER(a, b, time_write); LR_FILE_MEMBER(a, b, size); \
    LR_FILE_MEMBER(a, b, name)
#define LR_FILE_STAMPS(b) \
    LR_FILE_LAYOUT(_utimbuf, b); LR_FILE_MEMBER(_utimbuf, b, actime); \
    LR_FILE_MEMBER(_utimbuf, b, modtime)

LR_FILE_CHECK(sizeof(time_t) * 8 == LR_FILE_TIME_BITS);
LR_FILE_CHECK(sizeof(off_t) * 8 == LR_FILE_OFFSET_BITS);
LR_FILE_CHECK((time_t)-1 < 0 && (off_t)-1 < 0);
LR_FILE_CHECK(sizeof(wchar_t) == 2);
#if LR_FILE_TIME_BITS == 32
LR_FILE_STATUS(_stat, lr_stat32);
LR_FILE_SEARCH(_finddata_t, lr_finddata32);
LR_FILE_SEARCH(_wfinddata_t, lr_wfinddata32);
LR_FILE_SEARCH(_finddatai64_t, lr_finddata32i64);
LR_FILE_SEARCH(_wfinddatai64_t, lr_wfinddata32i64);
LR_FILE_STAMPS(lr_utimbuf32);
#if LR_FILE_OFFSET_BITS == 64
LR_FILE_STATUS(stat, lr_stat32i64);
#else
LR_FILE_STATUS(stat, lr_stat32);
#endif
#else
LR_FILE_STATUS(_stat, lr_stat64i32);
LR_FILE_SEARCH(_finddata_t, lr_finddata64i32);
LR_FILE_SEARCH(_wfinddata_t, lr_wfinddata64i32);
LR_FILE_SEARCH(_finddatai64_t, lr_finddata64);
LR_FILE_SEARCH(_wfinddatai64_t, lr_wfinddata64);
LR_FILE_STAMPS(lr_utimbuf64);
#if LR_FILE_OFFSET_BITS == 64
LR_FILE_STATUS(stat, lr_stat64);
#else
LR_FILE_STATUS(stat, lr_stat64i32);
#endif
#endif

#undef LR_FILE_STAMPS
#undef LR_FILE_SEARCH
#undef LR_FILE_STATUS
#undef LR_FILE_MEMBER
#undef LR_FILE_LAYOUT
#undef LR_FILE_CHECK
#endif
