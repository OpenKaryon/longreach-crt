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
    return status_controls();
}
