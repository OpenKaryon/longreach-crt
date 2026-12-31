// SPDX-License-Identifier: MIT
/* CI-only host client. All threads, files and synchronization belong to this
   disposable test process. No test object is a member of a shipping library. */
#include <longreach/calendar.h>
#include <longreach/files.h>
#include <longreach/h5.h>
#include <longreach/locale.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
typedef unsigned long (__stdcall *worker_fn)(void *);
OS void *__stdcall CreateThread(void *, lr_size_t, worker_fn, void *, unsigned long, unsigned long *);
OS void *__stdcall CreateEventW(void *, int, int, const lr_wchar_t *);
OS int __stdcall SetEvent(void *);
OS unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
OS int __stdcall GetExitCodeThread(void *, unsigned long *);
OS int __stdcall CloseHandle(void *);
OS void *__stdcall TlsGetValue(unsigned long);
OS unsigned long __stdcall GetLastError(void);
OS void __stdcall SetLastError(unsigned long);
OS void __stdcall Sleep(unsigned long);
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
OS void *__cdecl native_open(const char *, const char *);
OS int __cdecl native_close(void *);
OS int __cdecl memmove_s(void *, lr_size_t, const void *, lr_size_t);
OS int __cdecl _wutime64(const lr_wchar_t *, struct lr_utimbuf64 *);
OS int __cdecl _utime64(const char *, struct lr_utimbuf64 *);
OS struct lr_tm *__cdecl _gmtime64(const lr_time64_t *);
OS void __cdecl _lock_file(void *);
OS void __cdecl _unlock_file(void *);
extern unsigned long lr_locale_slot, lr_calendar_slot;

static int calls;
static void __cdecl invalid(const lr_wchar_t *a, const lr_wchar_t *b, const lr_wchar_t *c,
                            unsigned line, lr_uintptr_t reserved)
{
    (void)a; (void)b; (void)c; (void)line; (void)reserved;
    ++calls;
}

static int boundaries(void)
{
    char bytes[] = "abcd";
    if (_set_invalid_parameter_handler(invalid)) return 10;
    *_errno() = 0;
    if (memmove_s(bytes + 1, 2, "xyz", 3) != 34 || *_errno() != 34 || calls != 1)
        return 11;
    if (bytes[0] != 'a' || bytes[1] != 'b' || bytes[2] != 'c' || bytes[3] != 'd')
        return 12;
    if (memmove_s(bytes + 1, 2, bytes, 2) || bytes[1] != 'a' || bytes[2] != 'b')
        return 13;
    if (_configthreadlocale(3) != -1 || *_errno() != 22 || calls != 2)
        return 14;
    if (_set_invalid_parameter_handler(0) != invalid || _get_invalid_parameter_handler())
        return 15;
    return 0;
}

static int permissions(void)
{
    struct lr_utimbuf64 t = {946684800, 946684800};
    struct lr_stat64 before, after;
    if (_utime64("writable.dat", &t) || lr_u8stat64("writable.dat", &after) ||
        after.st_mtime != t.modtime) return 20;
    if (lr_u8stat64("protected.dat", &before) || before.st_mtime == t.modtime) return 21;
    *_errno() = 0;
    if (_utime64("protected.dat", &t) != -1 || *_errno() != 13) return 22;
    *_errno() = 0;
    if (_wutime64(L"protected.dat", &t) != -1 || *_errno() != 13) return 23;
    if (lr_u8stat64("protected.dat", &after) || after.st_mtime != before.st_mtime)
        return 24;
    return 0;
}

struct worker {
    void *ready, *thread;
    unsigned id;
};
static void *go, *shared;
static unsigned inside, entries;

static unsigned long __stdcall exercise(void *arg)
{
    struct worker *worker = arg;
    unsigned id = worker->id;
    const lr_time64_t seconds = id ? 946684800 : 978307200;
    if (!SetEvent(worker->ready) || WaitForSingleObject(go, 10000)) return 30;
    for (unsigned i = 0; i < 64; ++i) {
        if (_configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE ||
            _configthreadlocale(_ENABLE_PER_THREAD_LOCALE) != _DISABLE_PER_THREAD_LOCALE ||
            !lr_set_ctype(id ? "ru-RU.1251" : "C")) return 31;
        struct lr_tm *tm = _gmtime64(&seconds);
        if (!tm || !TlsGetValue(lr_calendar_slot) || !TlsGetValue(lr_locale_slot)) return 32;
        _lock_file(shared);
        unsigned previous = __atomic_fetch_add(&inside, 1, __ATOMIC_SEQ_CST);
        Sleep(0);
        __atomic_fetch_add(&entries, 1, __ATOMIC_SEQ_CST);
        __atomic_fetch_sub(&inside, 1, __ATOMIC_SEQ_CST);
        _unlock_file(shared);
        if (previous) return 33;
        if (tm->tm_year != (id ? 100 : 101)) return 35;
        // Both locales recognize the wide Cyrillic capital A. Only
        // the CP1251 worker should classify byte 0xC0 as uppercase.
        if (!_iswctype_l(0x0410, LR_UPPER, 0)) return 36;
        if (!!_isctype_l(0xc0, LR_UPPER, 0) != (int)id) return 37;
        SetLastError(4242);
        lr_thread_detach();
        if (GetLastError() != 4242 || TlsGetValue(lr_calendar_slot) ||
            TlsGetValue(lr_locale_slot)) return 34;
    }
    return 0;
}

static int workers(void)
{
    struct worker pair[2] = {{0}};
    shared = native_open("shared.dat", "w+b");
    go = CreateEventW(0, 1, 0, 0);
    if (!shared || !go) return 40;
    for (unsigned i = 0; i < 2; ++i) {
        pair[i].id = i;
        pair[i].ready = CreateEventW(0, 1, 0, 0);
        if (!pair[i].ready) exit(41);
        pair[i].thread = CreateThread(0, 0, exercise, &pair[i], 0, 0);
        if (!pair[i].thread || WaitForSingleObject(pair[i].ready, 10000)) exit(42);
    }
    if (!SetEvent(go)) exit(43);
    int status = 0;
    for (unsigned i = 0; i < 2; ++i) {
        unsigned long code;
        if (WaitForSingleObject(pair[i].thread, 20000) ||
            !GetExitCodeThread(pair[i].thread, &code)) exit(44);
        if (code) status = (int)code;
        if (!CloseHandle(pair[i].thread) || !CloseHandle(pair[i].ready)) status = 45;
    }
    lr_stream_forget(shared);
    if (!CloseHandle(go) || native_close(shared)) return 46;
    if (status) return status;
    if (entries != 128 || inside || _configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE)
        return 47;
    return 0;
}

__declspec(noreturn) void __cdecl security_entry(void)
{
    int code = boundaries();
    if (code) exit(code);
    puts("Bounds and invalid-parameter handler OK");
    code = permissions();
    if (code) exit(code);
    puts("File ACL and timestamp preservation OK");
    code = workers();
    if (code) exit(code);
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (lr_calendar_slot != ~0UL || lr_locale_slot != ~0UL) exit(48);
    exit(puts("Thread isolation, detach and FILE locking OK") < 0 ? 49 : 0);
}
