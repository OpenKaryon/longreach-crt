// SPDX-License-Identifier: MIT
#ifndef LONGREACH_FILE_PRIVATE_H
#define LONGREACH_FILE_PRIVATE_H
#include <longreach/stat.h>
#include <longreach/base.h>

#ifdef __cplusplus
extern "C" {
#endif

struct lr_timestamp {
    unsigned long low, high;
};

__declspec(dllimport) int *__cdecl _errno(void);
__declspec(dllimport) unsigned long __stdcall GetLastError(void);

static inline int lr_file_error(int code)
{
    *_errno() = code;
    return -1;
}

static inline int lr_file_invalid(int error)
{
    _invalid_parameter_handler handler = _get_invalid_parameter_handler();
    if (handler)
        handler(0, 0, 0, 0, 0);
    return lr_file_error(error);
}

static inline int lr_io_failure(unsigned long code)
{
    switch (code) {
    case 2: case 3: case 15: case 18:
    case 53: case 67: case 161: return lr_file_error(2); // Path or network name unavailable.
    case 5: case 19: case 32: case 33: return lr_file_error(13);
    case 6: return lr_file_error(9);
    case 8: case 14: return lr_file_error(12);
    case 87: case 123: return lr_file_error(22);
    case 206: return lr_file_error(38);
    default: return lr_file_error(5);
    }
}

static inline lr_time64_t lr_file_seconds(struct lr_timestamp t)
{
    return lr_filetime_to_unix(t.low, t.high);
}

__declspec(dllimport) void *__cdecl malloc(lr_size_t);
__declspec(dllimport) void __cdecl free(void *);
__declspec(dllimport) void *__stdcall CreateFileW(
    const lr_wchar_t *, unsigned long, unsigned long, void *, unsigned long, unsigned long, void *);
__declspec(dllimport) int __stdcall CloseHandle(void *);

unsigned lr_path_codepage(void);
lr_wchar_t *lr_decode_path(const char *path, unsigned cp);
void *lr_borrow_handle(int fd);
int lr_disk_status(void *handle, unsigned drive, int executable, struct lr_stat64 *record);
int lr_project32(struct lr_stat32 *, const struct lr_stat64 *);
int lr_project32i64(struct lr_stat32i64 *, const struct lr_stat64 *);
int lr_project64i32(struct lr_stat64i32 *, const struct lr_stat64 *);

#ifdef __cplusplus
}
#endif
#endif
