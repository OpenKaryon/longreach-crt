// SPDX-License-Identifier: MIT
#include "path_variant.h"

__declspec(dllimport) unsigned long __stdcall GetFullPathNameW(
    const lr_wchar_t *, unsigned long, lr_wchar_t *, lr_wchar_t **);

static unsigned lower(unsigned c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static int executable_name(const lr_wchar_t *name)
{
    const lr_wchar_t *end = name;
    while (*end)
        ++end;
    if (end - name < 4 || end[-4] != '.')
        return 0;
    static const char *const extensions[] = {"exe", "com", "bat", "cmd"};
    for (unsigned i = 0; i < 4; ++i) {
        const char *ext = extensions[i];
        if (lower(end[-3]) == (unsigned)ext[0] && lower(end[-2]) == (unsigned)ext[1] &&
            lower(end[-1]) == (unsigned)ext[2])
            return 1;
    }
    return 0;
}

int __cdecl _wstat64(const lr_wchar_t *path, struct lr_stat64 *out)
{
    if (!path || !out)
        return lr_file_invalid(22);
    if (!*path)
        return lr_file_error(2);
    lr_wchar_t storage[260];
    const lr_wchar_t *drive = path;
    if (path[0] == '\\' && path[1] == '\\' && path[2] == '?' && path[3] == '\\') {
        drive = path + 4;
    } else {
        /* Resolve relative paths only once even if another thread changes cwd. */
        unsigned long length = GetFullPathNameW(path, 260, storage, 0);
        if (!length)
            return lr_io_failure(GetLastError());
        if (length >= 260)
            return lr_file_error(38);
        path = drive = storage;
    }
    unsigned letter = lower(drive[0]);
    unsigned device = letter >= 'a' && letter <= 'z' && drive[1] == ':' ? letter - 'a' : 0;
    /* Query metadata only. Share read, write and delete. Allow directories. */
    void *handle = CreateFileW(path, 0, 7, 0, 3, 0x02000000UL, 0);
    if (handle == (void *)-1)
        return lr_io_failure(GetLastError());
    int rc = lr_disk_status(handle, device, executable_name(path), out);
    CloseHandle(handle);
    return rc;
}

LR_PATH_VARIANT(_wstat, lr_wchar_t, 32)
LR_PATH_VARIANT(_wstat, lr_wchar_t, 32i64)
LR_PATH_VARIANT(_wstat, lr_wchar_t, 64i32)
