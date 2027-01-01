// SPDX-License-Identifier: MIT
#include "owner.hpp"
#include <longreach/errors.h>
#include "path_variant.h"
#ifdef LR_P3_LCONV
#include "import_private.h"
#endif

extern "C" __declspec(dllimport) unsigned long __stdcall GetFullPathNameW(
    const lr_wchar_t *, unsigned long, lr_wchar_t *, lr_wchar_t **);

// Unlike search, status requests also publish the DOS error.
static int path_failure(unsigned long code)
{
    // System stat reports an invalid filesystem spelling (including
    // wildcards) as a missing file. Let Windows parse extended prefixes.
    if (code == 123) // ERROR_INVALID_NAME
        code = 2;    // ERROR_FILE_NOT_FOUND
    _set_doserrno(code);
    return lr_io_failure(code);
}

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

extern "C" int __cdecl _wstat64(const lr_wchar_t *path, lr_stat64 *out)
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
            return path_failure(GetLastError());
        if (length >= 260)
            return lr_file_error(38);
        path = drive = storage;
    }
    unsigned letter = lower(drive[0]);
    unsigned device = letter >= 'a' && letter <= 'z' && drive[1] == ':' ? letter - 'a' : 0;
    // Query the final entry itself, including a junction or a dangling
    // symbolic link. Never reinterpret the literal path as a search mask.
    constexpr unsigned long directory = 0x02000000UL; // FILE_FLAG_BACKUP_SEMANTICS
    constexpr unsigned long entry = 0x00200000UL;     // FILE_FLAG_OPEN_REPARSE_POINT
    void *handle = CreateFileW(path, 0, 7, 0, 3, directory | entry, 0);
    if (handle == (void *)-1)
        return path_failure(GetLastError());
    Owner<void, CloseHandle> file(handle);
    return lr_disk_status(file.get(), device, executable_name(path), out);
}

extern "C" int __cdecl _wstat32(const lr_wchar_t *path, lr_stat32 *out)
{
    return lr_status_as<_wstat64, lr_project32>(path, out);
}

extern "C" int __cdecl _wstat32i64(const lr_wchar_t *path, lr_stat32i64 *out)
{
    return lr_status_as<_wstat64, lr_project32i64>(path, out);
}

extern "C" int __cdecl _wstat64i32(const lr_wchar_t *path, lr_stat64i32 *out)
{
    return lr_status_as<_wstat64, lr_project64i32>(path, out);
}

#ifdef LR_P3_LCONV
// MinGW 13 declares _wstat as an imported _wstat64i32. Keep its slot
// beside the direct definition so both spellings share one implementation.
LR_BIND(_wstat64i32);
#endif
