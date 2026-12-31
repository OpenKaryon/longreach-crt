// SPDX-License-Identifier: MIT
#include "file_private.h"

struct handle_info {
    unsigned long attributes;
    struct lr_timestamp creation, access, write;
    unsigned long serial, high, low, links, index_high, index_low;
};
static_assert(sizeof(struct handle_info) == 52, "BY_HANDLE_FILE_INFORMATION");

extern "C" __declspec(dllimport) int __stdcall GetFileInformationByHandle(void *, struct handle_info *);

int lr_disk_status(void *handle, unsigned drive, int executable, struct lr_stat64 *record)
{
    struct handle_info data;
    if (!GetFileInformationByHandle(handle, &data))
        return lr_io_failure(GetLastError());
    int directory = (data.attributes & 16) != 0;
    unsigned long long bytes = ((unsigned long long)data.high << 32) | data.low;
    if (bytes > 0x7fffffffffffffffULL || data.links > 32767)
        return lr_file_error(34);
    unsigned mode = directory ? 0040000 : 0100000;
    mode |= (data.attributes & 1) ? 0444 : 0666;
    if (directory || executable)
        mode |= 0111;
    record->st_dev = record->st_rdev = drive;
    record->st_ino = 0;
    record->st_mode = (unsigned short)mode;
    record->st_nlink = data.links ? (short)data.links : 1;
    record->st_uid = record->st_gid = 0;
    record->st_size = directory ? 0 : (long long)bytes;
    record->st_atime = lr_file_seconds(data.access);
    record->st_mtime = lr_file_seconds(data.write);
    record->st_ctime = lr_file_seconds(data.creation);
    return 0;
}

// Preserve the other fields of a time32 status record when one date
// cannot be represented. Never wrap a future date into a negative year.
template<class Time>
static Time status_time(lr_time64_t value)
{
    if constexpr (sizeof(Time) == 4)
        if (value > 2147483647LL)
            return -1;
    return static_cast<Time>(value);
}

template<class Record>
static int project(Record& out, const lr_stat64& in)
{
    if constexpr (sizeof(out.st_size) == 4)
        if (in.st_size > 2147483647LL)
            return lr_file_error(34);

    out.st_dev = in.st_dev;
    out.st_ino = in.st_ino;
    out.st_mode = in.st_mode;
    out.st_nlink = in.st_nlink;
    out.st_uid = in.st_uid;
    out.st_gid = in.st_gid;
    out.st_rdev = in.st_rdev;
    out.st_size = in.st_size;
    out.st_atime = status_time<decltype(out.st_atime)>(in.st_atime);
    out.st_mtime = status_time<decltype(out.st_mtime)>(in.st_mtime);
    out.st_ctime = status_time<decltype(out.st_ctime)>(in.st_ctime);
    return 0;
}

int lr_project32(lr_stat32 *out, const lr_stat64 *in) { return project(*out, *in); }
int lr_project32i64(lr_stat32i64 *out, const lr_stat64 *in) { return project(*out, *in); }
int lr_project64i32(lr_stat64i32 *out, const lr_stat64 *in) { return project(*out, *in); }
