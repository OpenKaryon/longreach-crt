// SPDX-License-Identifier: MIT
#include <longreach/find.h>
#include "file_private.h"

struct search_data {
    unsigned long attributes;
    struct lr_timestamp created, accessed, written;
    unsigned long high, low, reserved[2];
    lr_wchar_t name[260], alternate[14];
};
_Static_assert(sizeof(struct search_data) == 592, "WIN32_FIND_DATAW");

__declspec(dllimport) void *__stdcall FindFirstFileW(const lr_wchar_t *, struct search_data *);
__declspec(dllimport) int __stdcall FindNextFileW(void *, struct search_data *);
__declspec(dllimport) int __stdcall FindClose(void *);
__declspec(dllimport) unsigned __stdcall GetACP(void);
__declspec(dllimport) int __stdcall WideCharToMultiByte(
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
                   int wide, unsigned cp, int time32, int size32)
{
    match->attributes = data->attributes == 0x80 ? 0 : data->attributes;
    match->created = lr_file_seconds(data->created);
    match->accessed = lr_file_seconds(data->accessed);
    match->written = lr_file_seconds(data->written);
    if (time32 && (match->created > 2147483647LL || match->accessed > 2147483647LL ||
                   match->written > 2147483647LL))
        return lr_file_error(34);
    if ((size32 && data->high) || data->high > 0x7fffffffUL)
        return lr_file_error(34);
    match->length = ((long long)data->high << 32) | data->low;
    if (wide) {
        for (unsigned i = 0; i < 260; ++i) {
            match->name.wide[i] = data->name[i];
            if (!data->name[i])
                return 0;
        }
        return lr_file_error(38);
    }
    if (!cp)
        cp = GetACP();
    int fallback = 0;
    int count = WideCharToMultiByte(cp, cp == 65001 ? 0 : 0x400, data->name, -1,
                                    match->name.narrow, 260, 0, cp == 65001 ? 0 : &fallback);
    if (!count)
        return lr_file_error(GetLastError() == 122 ? 34 : 42);
    return fallback ? lr_file_error(42) : 0;
}

/* Publish only a complete result. Failed continuation leaves the old
   caller record intact. A failed first conversion releases the search. */
static lr_search search(lr_search previous, const void *pattern, struct match *match,
                        int wide, int time32, int size32)
{
    struct search_data data;
    void *handle = (void *)previous;
    unsigned cp = wide ? 0 : lr_path_codepage();
    if (pattern) {
        lr_wchar_t *buffer = wide ? 0 : lr_decode_path(pattern, cp);
        if (!wide && !buffer)
            return -1;
        handle = FindFirstFileW(wide ? (const lr_wchar_t *)pattern : buffer, &data);
        unsigned long error = GetLastError();
        if (buffer)
            free(buffer);
        if (handle == (void *)-1)
            return lr_io_failure(error);
    } else if (!FindNextFileW(handle, &data)) {
        return lr_io_failure(GetLastError());
    }
    if (convert(match, &data, wide, cp, time32, size32)) {
        if (pattern)
            FindClose(handle);
        return -1;
    }
    return (lr_search)handle;
}

int __cdecl _findclose(lr_search handle)
{
    if (!FindClose((void *)handle))
        return lr_file_error(22);
    return 0;
}

#define SEARCH(prefix, suffix, unit, field) \
    static void prefix##publish##suffix(struct lr##prefix##data##suffix *out, const struct match *m) \
    { \
        out->attrib = m->attributes; \
        out->time_create = m->created; \
        out->time_access = m->accessed; \
        out->time_write = m->written; \
        out->size = m->length; \
        unsigned i = 0; \
        do { out->name[i] = m->name.field[i]; } while (out->name[i++]); \
    } \
    lr_search __cdecl prefix##first##suffix(const unit *pattern, struct lr##prefix##data##suffix *out) \
    { \
        if (!pattern || !out) \
            return lr_file_invalid(22); \
        struct match m; \
        lr_search value = search(0, pattern, &m, sizeof(unit) == 2, \
                                 sizeof(out->time_write) == 4, sizeof(out->size) == 4); \
        if (value != -1) \
            prefix##publish##suffix(out, &m); \
        return value; \
    } \
    int __cdecl prefix##next##suffix(lr_search handle, struct lr##prefix##data##suffix *out) \
    { \
        if (!out) \
            return lr_file_invalid(22); \
        struct match m; \
        if (search(handle, 0, &m, sizeof(unit) == 2, \
                   sizeof(out->time_write) == 4, sizeof(out->size) == 4) == -1) \
            return -1; \
        prefix##publish##suffix(out, &m); \
        return 0; \
    }

SEARCH(_find, 32, char, narrow)
SEARCH(_wfind, 32, lr_wchar_t, wide)
SEARCH(_find, 32i64, char, narrow)
SEARCH(_wfind, 32i64, lr_wchar_t, wide)
SEARCH(_find, 64i32, char, narrow)
SEARCH(_wfind, 64i32, lr_wchar_t, wide)
SEARCH(_find, 64, char, narrow)
SEARCH(_wfind, 64, lr_wchar_t, wide)
