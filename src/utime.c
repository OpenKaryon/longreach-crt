// SPDX-License-Identifier: MIT
#include <longreach/utime.h>
#include <longreach/time.h>
#include "file_private.h"

__declspec(dllimport) int __stdcall SetFileTime(
    void *, const struct lr_timestamp *, const struct lr_timestamp *, const struct lr_timestamp *);

static int stamp(struct lr_timestamp *out, lr_time64_t value)
{
    if (value < 0 || value > 32535215999LL)
        return lr_file_error(22);
    unsigned long long units = (unsigned)value * 10000000ULL + 116444736000000000ULL;
    out->low = (unsigned long)units;
    out->high = (unsigned long)(units >> 32) + (unsigned long)(value >> 32) * 10000000UL;
    return 0;
}

static int update(void *handle, const struct lr_utimbuf64 *times)
{
    struct lr_timestamp access, write;
    if (times) {
        if (stamp(&access, times->actime) || stamp(&write, times->modtime))
            return -1;
    } else {
        if (stamp(&access, _time64(0)))
            return -1;
        write = access;
    }
    if (!SetFileTime(handle, 0, &access, &write))
        return lr_io_failure(GetLastError());
    return 0;
}

int __cdecl _futime64(int fd, struct lr_utimbuf64 *times)
{
    void *handle = lr_borrow_handle(fd);
    return handle ? update(handle, times) : -1;
}

int __cdecl _wutime64(const lr_wchar_t *name, struct lr_utimbuf64 *times)
{
    if (!name)
        return lr_file_invalid(22);
    /* Require write access to an existing file, with no directory flag. */
    void *handle = CreateFileW(name, 0x40000000UL, 7, 0, 3, 0, 0);
    if (handle == (void *)-1)
        return lr_io_failure(GetLastError());
    int rc = update(handle, times);
    CloseHandle(handle);
    return rc;
}

int __cdecl _utime64(const char *name, struct lr_utimbuf64 *times)
{
    lr_wchar_t *wide = lr_decode_path(name, lr_path_codepage());
    if (!wide)
        return -1;
    int rc = _wutime64(wide, times);
    free(wide);
    return rc;
}

static struct lr_utimbuf64 *expand(struct lr_utimbuf64 *dest, const struct lr_utimbuf32 *times)
{
    if (!times)
        return 0;
    dest->actime = times->actime;
    dest->modtime = times->modtime;
    return dest;
}

int __cdecl _futime32(int fd, struct lr_utimbuf32 *times)
{
    struct lr_utimbuf64 full;
    return _futime64(fd, expand(&full, times));
}

int __cdecl _wutime32(const lr_wchar_t *name, struct lr_utimbuf32 *times)
{
    struct lr_utimbuf64 full;
    return _wutime64(name, expand(&full, times));
}

int __cdecl _utime32(const char *name, struct lr_utimbuf32 *times)
{
    struct lr_utimbuf64 full;
    return _utime64(name, expand(&full, times));
}
