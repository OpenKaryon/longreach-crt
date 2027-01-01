// SPDX-License-Identifier: MIT
/* Internal translation test. Exercise the Win32 result codes offline. */
#include "../src/file_private.h"
#include <longreach/errors.h>

#define OS __declspec(dllimport)
OS int __stdcall DeleteFileW(const lr_wchar_t *);
OS int __cdecl native_status(const char *, struct lr_stat64 *);
OS int __cdecl native_wstatus(const lr_wchar_t *, struct lr_stat64 *);

static int compare_status(const char *path, const lr_wchar_t *wide, int found)
{
    for (int i = 0; i < 4; ++i) {
        struct lr_stat64 st;
        unsigned long dos;
        if (_set_doserrno(999)) return 211;
        *_errno() = 0;
        int rc = i == 0 ? _stat64(path, &st) : i == 1 ? native_status(path, &st) :
                 i == 2 ? _wstat64(wide, &st) : native_wstatus(wide, &st);
        int error = *_errno();
        if (_get_doserrno(&dos)) return 212;
        if (found ? (rc || st.st_size != 0) : (rc != -1 || error != 2 || dos != 2))
            return 213 + i;
    }
    return 0;
}

static int status_controls(void)
{
    void *file = CreateFileW(L"lr-held.dat", 0xc0000000UL, 0, 0, 1, 0x80, 0);
    if (file == (void *)-1) return 217;
    int rc = compare_status("lr-held.dat", L"lr-held.dat", 1);
    if (!CloseHandle(file)) return 218;
    if (!rc) rc = compare_status("lr-held.dat", L"lr-held.dat", 1);
    if (!rc) rc = compare_status("lr-he*.dat", L"lr-he*.dat", 0);
    if (!rc) rc = compare_status("lr-hel?.dat", L"lr-hel?.dat", 0);
    if (!rc) rc = compare_status("absent-<.dat", L"absent-<.dat", 0);
    // Some native search paths treat '<' as a DOS wildcard and can return
    // metadata for lr-held.dat. LR status must never select another file.
    struct lr_stat64 st;
    if (!rc && (_stat64("lr-<.dat", &st) != -1 || *_errno() != 2 ||
                _wstat64(L"lr-<.dat", &st) != -1 || *_errno() != 2)) rc = 220;
    if (!DeleteFileW(L"lr-held.dat")) return 219;
    return rc;
}

OS int __cdecl _open(const char *, int, ...);
OS int __cdecl _close(int);

// The directory fixture supplies both the time32 ceiling and a 2040
// timestamp. Query it through all path and descriptor forms.
int date_status(const char *path, const lr_wchar_t *wide, lr_time64_t expected)
{
    int fd = _open(path, 0x8000);
    if (fd < 0) return 230;
    int status = 0;
    for (int op = 0; op < 3; ++op) {
        struct lr_stat32 small;
        struct lr_stat32i64 large;
        struct lr_stat64 full;
#define QUERY(bits, dest) (op == 0 ? _stat##bits(path, dest) : \
                           op == 1 ? _wstat##bits(wide, dest) : _fstat##bits(fd, dest))
        lr_time64_t projected = expected > 2147483647LL ? -1 : expected;
        if (QUERY(32, &small) || QUERY(32i64, &large) || QUERY(64, &full) ||
            full.st_mtime != expected || small.st_mtime != projected ||
            large.st_mtime != projected || small.st_size != full.st_size ||
            large.st_size != full.st_size || small.st_mode != full.st_mode ||
            large.st_mode != full.st_mode) status = 231 + op;
#undef QUERY
    }
    if (_close(fd) && !status) status = 234;
    return status;
}

static int timestamp_fields(void)
{
    struct lr_stat64 in = {0};
    struct lr_stat32 small;
    struct lr_stat32i64 large;
    struct lr_stat64i32 full;
    in.st_size = 17;
    in.st_atime = 2147483648LL;
    in.st_mtime = 2147483647LL;
    in.st_ctime = 2208988800LL;
    if (lr_project32(&small, &in) || lr_project32i64(&large, &in) ||
        lr_project64i32(&full, &in)) return 235;
    if (small.st_atime != -1 || small.st_mtime != 2147483647 || small.st_ctime != -1 ||
        large.st_atime != -1 || large.st_mtime != 2147483647 || large.st_ctime != -1 ||
        full.st_atime != in.st_atime || full.st_mtime != in.st_mtime ||
        full.st_ctime != in.st_ctime) return 236;
    in.st_size = 2147483648LL;
    if (lr_project32(&small, &in) != -1 || *_errno() != 34 || small.st_size != 17 ||
        lr_project32i64(&large, &in) || large.st_size != in.st_size) return 237;
    return 0;
}

OS int __stdcall CreateDirectoryW(const lr_wchar_t *, void *);
OS int __stdcall RemoveDirectoryW(const lr_wchar_t *);
OS unsigned long __stdcall GetFullPathNameW(const lr_wchar_t *, unsigned long,
                                            lr_wchar_t *, lr_wchar_t **);
OS int __stdcall DeviceIoControl(void *, unsigned long, void *, unsigned long,
                                 void *, unsigned long, unsigned long *, void *);
OS int __stdcall SetFileTime(void *, const void *, const void *, const void *);

static const lr_wchar_t target[] = L"lr-target";
static const lr_wchar_t link_name[] = L"lr-junction";

static int make_junction(void)
{
    // NTFS mount point data. Offsets and lengths are in bytes, relative
    // to path. The internal and display names are both NUL terminated.
    struct {
        unsigned long tag;
        unsigned short length, reserved, offset, bytes, display, display_bytes;
        lr_wchar_t path[526];
    } data = {0};
    data.tag = 0xa0000003UL;
    data.path[0] = data.path[3] = '\\';
    data.path[1] = data.path[2] = '?';
    unsigned long n = GetFullPathNameW(target, 260, data.path + 4, 0);
    if (!n || n >= 260 || data.path[5] != ':') return 1;
    data.bytes = (unsigned short)(2 * (n + 4));
    data.display = data.bytes + 2;
    data.display_bytes = (unsigned short)(2 * n);
    data.length = 8 + data.display + data.display_bytes + 2;
    for (unsigned i = 0; i < n; ++i)
        data.path[n + 5 + i] = data.path[4 + i];
    void *h = CreateFileW(link_name, 0x40000000UL, 0, 0, 3, 0x02200000UL, 0);
    if (h == (void *)-1) return 1;
    unsigned long returned;
    int ok = DeviceIoControl(h, 0x900a4, &data, 8 + data.length, 0, 0, &returned, 0);
    return !CloseHandle(h) || !ok;
}

static int entry_status(lr_time64_t *stamp, int detached)
{
    struct lr_stat64 a, b, c, d;
    if (_stat64("lr-junction", &a) || _wstat64(link_name, &b) ||
        native_status("lr-junction", &c) || native_wstatus(link_name, &d) ||
        !(a.st_mode & 0040000) || a.st_mode != b.st_mode ||
        a.st_mode != c.st_mode || a.st_mode != d.st_mode ||
        a.st_mtime != b.st_mtime || a.st_mtime == 946684800 ||
        (detached && a.st_mtime != *stamp)) return 1;
    *stamp = a.st_mtime;
    return 0;
}

static int junction_status(void)
{
    if (!CreateDirectoryW(target, 0)) return 150;
    if (!CreateDirectoryW(link_name, 0)) { RemoveDirectoryW(target); return 151; }
    int failed = make_junction();
    // Distinguish the target from its link even on coarse clocks.
    long long year_2000 = 125911584000000000LL;
    void *dir = CreateFileW(target, 256, 7, 0, 3, 0x02000000UL, 0);
    if (dir == (void *)-1) failed = 1;
    else {
        if (!SetFileTime(dir, 0, 0, &year_2000)) failed = 1;
        if (!CloseHandle(dir)) failed = 1;
    }
    lr_time64_t stamp = 0;
    struct lr_stat64 st;
    if (!failed && (_wstat64(target, &st) || st.st_mtime != 946684800 ||
                    entry_status(&stamp, 0))) failed = 1;
    if (!RemoveDirectoryW(target)) failed = 1;
    if (!failed && entry_status(&stamp, 1)) failed = 1;
    if (!RemoveDirectoryW(link_name)) failed = 1;
    return failed ? 152 : 0;
}

int path_errors(void)
{
    const unsigned long missing[] = {53, 67, 161};
    for (unsigned i = 0; i < sizeof(missing) / sizeof(*missing); ++i) {
        *_errno() = 0;
        if (lr_io_failure(missing[i]) != -1 || *_errno() != 2)
            return 60 + (int)i;
    }
    struct lr_stat64 record;
    unsigned long dos = 0;
    if (_set_doserrno(999) || _wstat64(L"lr-missing.dat", &record) != -1 ||
        *_errno() != 2 || _get_doserrno(&dos) || dos != 2)
        return 101;
    if (_set_doserrno(999) || _stat64("lr-missing.dat", &record) != -1 ||
        *_errno() != 2 || _get_doserrno(&dos) || dos != 2)
        return 102;
    int status = timestamp_fields();
    if (!status) status = status_controls();
    return status ? status : junction_status();
}
