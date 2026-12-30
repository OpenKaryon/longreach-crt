// SPDX-License-Identifier: MIT
#ifndef LONGREACH_FILES_H
#define LONGREACH_FILES_H
#include <longreach/calendar.h>

/* Keep time width independent from the signed length field. */
#pragma pack(push, 8)
struct lr_stat32 {
    unsigned st_dev;
    unsigned short st_ino, st_mode;
    short st_nlink, st_uid, st_gid;
    unsigned st_rdev;
    long st_size;
    lr_time32_t st_atime, st_mtime, st_ctime;
};

struct lr_stat32i64 {
    unsigned st_dev;
    unsigned short st_ino, st_mode;
    short st_nlink, st_uid, st_gid;
    unsigned st_rdev;
    long long st_size;
    lr_time32_t st_atime, st_mtime, st_ctime;
};

struct lr_stat64i32 {
    unsigned st_dev;
    unsigned short st_ino, st_mode;
    short st_nlink, st_uid, st_gid;
    unsigned st_rdev;
    long st_size;
    lr_time64_t st_atime, st_mtime, st_ctime;
};

struct lr_stat64 {
    unsigned st_dev;
    unsigned short st_ino, st_mode;
    short st_nlink, st_uid, st_gid;
    unsigned st_rdev;
    long long st_size;
    lr_time64_t st_atime, st_mtime, st_ctime;
};

struct lr_utimbuf32 {
    lr_time32_t actime, modtime;
};

struct lr_utimbuf64 {
    lr_time64_t actime, modtime;
};
struct lr_finddata32 {
    unsigned attrib;
    lr_time32_t time_create, time_access, time_write;
    unsigned long size;
    char name[260];
};

struct lr_wfinddata32 {
    unsigned attrib;
    lr_time32_t time_create, time_access, time_write;
    unsigned long size;
    lr_wchar_t name[260];
};

struct lr_finddata32i64 {
    unsigned attrib;
    lr_time32_t time_create, time_access, time_write;
    long long size;
    char name[260];
};

struct lr_wfinddata32i64 {
    unsigned attrib;
    lr_time32_t time_create, time_access, time_write;
    long long size;
    lr_wchar_t name[260];
};

struct lr_finddata64i32 {
    unsigned attrib;
    lr_time64_t time_create, time_access, time_write;
    unsigned long size;
    char name[260];
};

struct lr_wfinddata64i32 {
    unsigned attrib;
    lr_time64_t time_create, time_access, time_write;
    unsigned long size;
    lr_wchar_t name[260];
};

struct lr_finddata64 {
    unsigned attrib;
    lr_time64_t time_create, time_access, time_write;
    long long size;
    char name[260];
};

struct lr_wfinddata64 {
    unsigned attrib;
    lr_time64_t time_create, time_access, time_write;
    long long size;
    lr_wchar_t name[260];
};
#pragma pack(pop)

#ifdef __cplusplus
extern "C" {
#endif
int __cdecl lr_u8stat64(const char *path, struct lr_stat64 *record);
#ifdef __cplusplus
}
#endif
#endif
