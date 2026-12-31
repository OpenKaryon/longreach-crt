// SPDX-License-Identifier: MIT
#include "owner.hpp"
#include <longreach/find.h>
#include "file_private.h"

struct search_data {
    unsigned long attributes;
    struct lr_timestamp created, accessed, written;
    unsigned long high, low, reserved[2];
    union {
        struct { lr_wchar_t name[260], alternate[14]; } wide;
        struct { char name[260], alternate[14]; } ansi;
    } names;
};
static_assert(__builtin_offsetof(struct search_data, names) == 44, "WIN32_FIND_DATA prefix");
static_assert(sizeof(struct search_data) == 592, "WIN32_FIND_DATAW");

extern "C" __declspec(dllimport) void *__stdcall FindFirstFileA(const char *, struct search_data *);
extern "C" __declspec(dllimport) int __stdcall FindNextFileA(void *, struct search_data *);
extern "C" __declspec(dllimport) void *__stdcall FindFirstFileW(const lr_wchar_t *, struct search_data *);
extern "C" __declspec(dllimport) int __stdcall FindNextFileW(void *, struct search_data *);
extern "C" __declspec(dllimport) int __stdcall FindClose(void *);
extern "C" __declspec(dllimport) unsigned __stdcall GetACP(void);
extern "C" __declspec(dllimport) int __stdcall AreFileApisANSI(void);
extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(
    unsigned, unsigned long, const lr_wchar_t *, int, char *, int, const char *, int *);

struct match {
    unsigned attributes;
    lr_time64_t created, accessed, written;
    long long length;
    union {
        lr_wchar_t wide[260];
        char narrow[260];
    } name;
};

static int convert(struct match *match, const struct search_data *data,
                   bool wide, bool ansi, unsigned cp, bool time32, bool size32)
{
    match->attributes = data->attributes == 0x80 ? 0 : data->attributes;
    match->created = lr_file_seconds(data->created);
    match->accessed = lr_file_seconds(data->accessed);
    match->written = lr_file_seconds(data->written);
    // A time32 search still returns the entry. Only the overflowing
    // timestamp becomes unavailable, as in the native x86 find record.
    if (time32) {
        if (match->created > 2147483647LL) match->created = -1;
        if (match->accessed > 2147483647LL) match->accessed = -1;
        if (match->written > 2147483647LL) match->written = -1;
    }
    if (!size32 && data->high > 0x7fffffffUL)
        return lr_file_error(34);
    /* Legacy find records expose the unsigned low DWORD even on large
       files. A truncated size is not the end of directory enumeration. */
    match->length = size32 ? data->low : ((long long)data->high << 32) | data->low;
    if (wide || ansi) {
        for (unsigned i = 0; i < 260; ++i) {
            if (wide)
                match->name.wide[i] = data->names.wide.name[i];
            else
                match->name.narrow[i] = data->names.ansi.name[i];
            if (wide ? !data->names.wide.name[i] : !data->names.ansi.name[i])
                return 0;
        }
        return lr_file_error(38);
    }
    match->name.narrow[0] = 0; // Start the narrow member before the OS writes to it.
    // Let Windows select the code page's default character for an
    // unrepresentable name. Only a wide search preserves exact identity.
    int count = WideCharToMultiByte(cp, cp == 65001 ? 0 : 0x400, data->names.wide.name, -1,
                                    match->name.narrow, 260, 0, 0);
    if (!count)
        return lr_file_error(GetLastError() == 122 ? 34 : 42);
    return 0;
}

static int first_failure(unsigned long code)
{
    // XP reports ERROR_FILENAME_EXCED_RANGE for an oversized pattern.
    // Its _findfirst64 maps this to EINVAL. Newer hosts may instead
    // report a missing file, which retains the normal ENOENT mapping.
    return code == 206 ? lr_file_error(22) : lr_io_failure(code);
}

/* Publish only a complete result. Failed continuation leaves the old
   caller record intact. A failed first conversion releases the search. */
static lr_search search(lr_search previous, const void *pattern, struct match *match,
                        bool wide, bool time32, bool size32)
{
    struct search_data data;
    data.names.wide.name[0] = 0;
    void *handle = (void *)previous;
    // The A APIs accept OEM patterns after SetFileApisToOEM. Keep the
    // same input encoding as stat and utime, including the C default.
    unsigned acp = wide ? 0 : GetACP();
    unsigned cp = wide ? 0 : lr_path_codepage();
    if (!cp)
        cp = acp;
    bool ansi = !wide && cp == acp && AreFileApisANSI();
    if (ansi) {
        data.names.ansi.name[0] = 0;
        if (pattern) {
            handle = FindFirstFileA((const char *)pattern, &data);
            if (handle == (void *)-1)
                return first_failure(GetLastError());
        } else if (!FindNextFileA(handle, &data)) {
            return lr_io_failure(GetLastError());
        }
    } else if (pattern) {
        unsigned long error;
        {
            Owner<lr_wchar_t, free> path(wide ? nullptr :
                lr_decode_path(static_cast<const char*>(pattern), cp));
            if (!wide && !path.get())
                return -1;
            handle = FindFirstFileW(wide ? static_cast<const lr_wchar_t*>(pattern) : path.get(), &data);
            error = GetLastError();
        }
        if (handle == (void *)-1)
            return first_failure(error);
    } else if (!FindNextFileW(handle, &data)) {
        return lr_io_failure(GetLastError());
    }
    // Only the initial lookup owns the search until publication.
    Owner<void, FindClose> pending(pattern ? handle : nullptr);
    if (convert(match, &data, wide, ansi, cp, time32, size32))
        return -1;
    return reinterpret_cast<lr_search>(pattern ? pending.release() : handle);
}

int __cdecl _findclose(lr_search handle)
{
    if (!FindClose((void *)handle))
        return lr_file_error(22);
    return 0;
}

namespace {
template<class Record>
void publish(Record& out, const match& m)
{
    out.attrib = m.attributes;
    out.time_create = m.created;
    out.time_access = m.accessed;
    out.time_write = m.written;
    out.size = m.length;
    unsigned i = 0;
    do {
        if constexpr (sizeof(out.name[0]) == 2)
            out.name[i] = m.name.wide[i];
        else
            out.name[i] = m.name.narrow[i];
    } while (out.name[i++]);
}

template<class Record>
lr_search lookup(lr_search handle, const void *pattern, Record *out)
{
    if (!out)
        return lr_file_invalid(22);
    match m;
    auto value = search(handle, pattern, &m, sizeof(out->name[0]) == 2,
                        sizeof(out->time_write) == 4, sizeof(out->size) == 4);
    if (value != -1)
        publish(*out, m);
    return value;
}
}

// Keep the C entry names and the wide/narrow argument types explicit.
lr_search __cdecl _findfirst32(const char *p, lr_finddata32 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _findnext32(lr_search h, lr_finddata32 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _wfindfirst32(const lr_wchar_t *p, lr_wfinddata32 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _wfindnext32(lr_search h, lr_wfinddata32 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _findfirst32i64(const char *p, lr_finddata32i64 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _findnext32i64(lr_search h, lr_finddata32i64 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _wfindfirst32i64(const lr_wchar_t *p, lr_wfinddata32i64 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _wfindnext32i64(lr_search h, lr_wfinddata32i64 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _findfirst64i32(const char *p, lr_finddata64i32 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _findnext64i32(lr_search h, lr_finddata64i32 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _wfindfirst64i32(const lr_wchar_t *p, lr_wfinddata64i32 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _wfindnext64i32(lr_search h, lr_wfinddata64i32 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _findfirst64(const char *p, lr_finddata64 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _findnext64(lr_search h, lr_finddata64 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
lr_search __cdecl _wfindfirst64(const lr_wchar_t *p, lr_wfinddata64 *out)
{
    return p ? lookup(0, p, out) : lr_file_invalid(22);
}
int __cdecl _wfindnext64(lr_search h, lr_wfinddata64 *out)
{
    return lookup(h, nullptr, out) == -1 ? -1 : 0;
}
