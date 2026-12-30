// SPDX-License-Identifier: MIT
#include "file_private.h"

__declspec(dllimport) unsigned long __stdcall GetFileType(void *);
__declspec(dllimport) int __stdcall GetFileSizeEx(void *, long long *);

long long __cdecl _filelengthi64(int fd)
{
    void *handle = lr_borrow_handle(fd);
    long long length;
    if (!handle)
        return -1;
    if (!GetFileSizeEx(handle, &length))
        return lr_io_failure(GetLastError());
    return length;
}

int __cdecl _fstat64(int fd, struct lr_stat64 *out)
{
    if (!out)
        return lr_file_invalid(22);
    void *handle = lr_borrow_handle(fd);
    if (!handle)
        return -1;
    unsigned long kind = GetFileType(handle);
    if (kind == 1)
        return lr_disk_status(handle, 0, 0, out);
    if (kind != 2 && kind != 3)
        return lr_file_error(9);
    out->st_dev = out->st_rdev = (unsigned)fd;
    out->st_nlink = 1;
    out->st_mode = kind == 2 ? 0020000 : 0010000;
    out->st_ino = out->st_uid = out->st_gid = 0;
    out->st_size = out->st_atime = out->st_ctime = out->st_mtime = 0;
    return 0;
}

int __cdecl _fstat32(int fd, struct lr_stat32 *out)
{
    struct lr_stat64 record;
    if (!out)
        return lr_file_invalid(22);
    if (_fstat64(fd, &record))
        return -1;
    return lr_project32(out, &record);
}

int __cdecl _fstat32i64(int fd, struct lr_stat32i64 *out)
{
    struct lr_stat64 record;
    if (!out)
        return lr_file_invalid(22);
    if (_fstat64(fd, &record))
        return -1;
    return lr_project32i64(out, &record);
}

int __cdecl _fstat64i32(int fd, struct lr_stat64i32 *out)
{
    struct lr_stat64 record;
    if (!out)
        return lr_file_invalid(22);
    if (_fstat64(fd, &record))
        return -1;
    return lr_project64i32(out, &record);
}
