// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/locale.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl malloc(lr_size_t);
OS void __cdecl free(void *);
OS void *__cdecl _aligned_malloc(lr_size_t, lr_size_t);
OS void __cdecl _aligned_free(void *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl fprintf(void *, const char *, ...);
OS int __cdecl fflush(void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl fseeko64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);
OS int __cdecl _gmtime64_s(struct lr_tm *, const lr_time64_t *);
OS double __cdecl _difftime32(lr_time32_t, lr_time32_t);
OS double __cdecl _difftime64(lr_time64_t, lr_time64_t);
OS struct lr_tm *__cdecl _gmtime64(const lr_time64_t *);
OS void __cdecl _lock_file(void *);
OS void __cdecl _unlock_file(void *);

static int positive(void)
{
    void *p = malloc(16);
    void *q = _aligned_malloc(32, 16);
    if (!p || !q || ((__UINTPTR_TYPE__)q & 15))
        return 1;
    free(p);
    _aligned_free(q);
    lr_locale_t locale = _create_locale(LR_LC_ALL, "C");
    if (!locale)
        return 2;
    char *end;
    double value = _strtod_l("25.75", &end, locale);
    void *pointer = 0;
    int number = 0;
    int scanned = _sscanf_l("42 0x20", "%d %p", locale, &number, &pointer);
    _free_locale(locale);
    if (value != 25.75 || *end || scanned != 2 || number != 42 || pointer != (void *)32)
        return 3;
    const lr_time64_t seconds = 946684800;
    if (_difftime32(100, 0) != 100 || _difftime32(0, 100) != -100 ||
        _difftime64(100, 0) != 100 || _difftime64(0, 100) != -100 ||
        _difftime32(0, 0) != 0 || _difftime64(0, 0) != 0 ||
        _difftime64(9007199254740993LL, 9007199254740992LL) != 1)
        return 11;
    struct lr_tm calendar;
    if (_gmtime64_s(&calendar, &seconds) || calendar.tm_year != 100 || calendar.tm_mon ||
        calendar.tm_mday != 1 || calendar.tm_wday != 6 || !_gmtime64(&seconds))
        return 4;
    if (_configthreadlocale(_ENABLE_PER_THREAD_LOCALE) != _DISABLE_PER_THREAD_LOCALE ||
        !lr_set_ctype("ru-RU.UTF-8"))
        return 5;
    lr_thread_detach();
    if (_configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE)
        return 6;
    void *file = tmpfile();
    if (!file || lr_stream_use_native_position(file))
        return 7;
    _lock_file(file);
    _unlock_file(file);
    if (fprintf(file, "%d", 42) != 2 || fflush(file) || _ftelli64(file) != 2 || fseeko64(file, 0, 0))
        return 8;
    char bytes[3];
    if (fread(bytes, 1, sizeof(bytes), file) != 2 || bytes[0] != '4' || bytes[1] != '2')
        return 9;
    lr_stream_forget(file);
    return native_close(file) ? 10 : 0;
}

__declspec(noreturn) void __cdecl positive_entry(void)
{
    int status = positive();
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT positive checks OK") < 0)
        status = 11;
    exit(status);
}
