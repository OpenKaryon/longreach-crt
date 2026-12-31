// SPDX-License-Identifier: MIT
#include <longreach/files.h>
#include <longreach/h5.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__stdcall CreateFileW(const lr_wchar_t *, unsigned long, unsigned long, void *,
                               unsigned long, unsigned long, void *);
OS int __stdcall CloseHandle(void *);
OS int __stdcall DeleteFileW(const lr_wchar_t *);
OS int __cdecl _wutime64(const lr_wchar_t *, struct lr_utimbuf64 *);
typedef __INTPTR_TYPE__ search_handle;
int __cdecl _findclose(search_handle);
int path_errors(void);

static const lr_wchar_t *const names[] = {L"lr-ts-a.dat", L"lr-ts-b.dat", L"lr-ts-c.dat"};
static const lr_time64_t stamps[] = {946684800, 2208988800LL, 2147483647};

#define SEARCH(label, first, next, record, unit, pattern, single) \
search_handle __cdecl first(const unit *, struct record *); \
int __cdecl next(search_handle, struct record *); \
static int label(void) \
{ \
    struct record entry; \
    const lr_time64_t future = sizeof(entry.time_write) == 4 ? -1 : stamps[1]; \
    search_handle h = first(single, &entry); \
    if (h == -1) return 1; \
    if (_findclose(h) || entry.time_write != future || entry.time_access != stamps[0]) return 2; \
    h = first(pattern, &entry); \
    if (h == -1) return 3; \
    unsigned seen = 0; \
    do { \
        unsigned i = (unsigned)entry.name[6] - 'a'; \
        if (i > 2 || (seen & (1U << i)) || \
            entry.time_write != (i == 1 ? future : stamps[i])) { \
            _findclose(h); \
            return 4; \
        } \
        seen |= 1U << i; \
    } while (!next(h, &entry)); \
    return _findclose(h) || seen != 7 ? 5 : 0; \
}

SEARCH(small, _findfirst32, _findnext32, lr_finddata32, char, "lr-ts-?.dat", "lr-ts-b.dat")
SEARCH(large, _findfirst32i64, _findnext32i64, lr_finddata32i64, char, "lr-ts-?.dat", "lr-ts-b.dat")
SEARCH(wsmall, _wfindfirst32, _wfindnext32, lr_wfinddata32, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")
SEARCH(wlarge, _wfindfirst32i64, _wfindnext32i64, lr_wfinddata32i64, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")
SEARCH(full, _findfirst64, _findnext64, lr_finddata64, char, "lr-ts-?.dat", "lr-ts-b.dat")

__declspec(noreturn) void __cdecl find_time_entry(void)
{
    int status = path_errors();
    unsigned created = 0;
    for (unsigned i = 0; !status && i < 3; ++i) {
        void *file = CreateFileW(names[i], 0x40000000UL, 0, 0, 1, 0x80, 0);
        if (file == (void *)-1) { status = 70; break; }
        ++created;
        struct lr_utimbuf64 times = {stamps[0], stamps[i]};
        if (!CloseHandle(file) || _wutime64(names[i], &times)) status = 71;
    }
    int (*const cases[])(void) = {small, large, wsmall, wlarge, full};
    for (unsigned i = 0; !status && i < sizeof(cases) / sizeof(*cases); ++i) {
        int failure = cases[i]();
        if (failure) status = (int)i * 10 + failure;
    }
    while (created)
        if (!DeleteFileW(names[--created]) && !status) status = 72;
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT directory times OK") < 0) status = 73;
    exit(status);
}
