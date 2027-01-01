// SPDX-License-Identifier: MIT
#include "path_variant.h"
#ifdef LR_P3_LCONV
#include "import_private.h"
#endif

extern "C" __declspec(dllimport) unsigned long __stdcall GetFileType(void *);
extern "C" __declspec(dllimport) int __stdcall PeekNamedPipe(
    void *, void *, unsigned long, unsigned long *, unsigned long *, unsigned long *);
extern "C" __declspec(dllimport) int __stdcall GetFileSizeEx(void *, long long *);

extern "C" long long __cdecl _filelengthi64(int fd)
{
    void *handle = lr_borrow_handle(fd);
    long long length;
    if (!handle)
        return -1;
    if (!GetFileSizeEx(handle, &length))
        return lr_io_failure(GetLastError());
    return length;
}

extern "C" int __cdecl _fstat64(int fd, lr_stat64 *out)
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
    out->st_atime = out->st_ctime = out->st_mtime = 0;
    // The pipe size is the unread byte count at the descriptor. A
    // write-only or disconnected end can still have a valid status.
    unsigned long available = 0;
    out->st_size = kind == 3 && PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)
        ? available : 0;
    return 0;
}

extern "C" int __cdecl _fstat32(int fd, lr_stat32 *out)
{
    return lr_status_as<_fstat64, lr_project32>(fd, out);
}

extern "C" int __cdecl _fstat32i64(int fd, lr_stat32i64 *out)
{
    return lr_status_as<_fstat64, lr_project32i64>(fd, out);
}

extern "C" int __cdecl _fstat64i32(int fd, lr_stat64i32 *out)
{
    return lr_status_as<_fstat64, lr_project64i32>(fd, out);
}

#ifdef LR_P3_LCONV
LR_BIND(_fstat64i32);
#endif
