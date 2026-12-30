// SPDX-License-Identifier: MIT
/* Link only. The caller supplies live streams and argument lists.
   Each operation has its own FILE and its own argument list. */
#define LR_LOCALE_CONTROL_INDIRECT
#include <longreach/h5.h>
#include <longreach/locale.h>
#include <longreach/stream.h>

#define SLOT __declspec(dllimport)
SLOT void *__cdecl _aligned_malloc(lr_size_t, lr_size_t);
SLOT void __cdecl _aligned_free(void *);
SLOT void *__cdecl malloc(lr_size_t);
SLOT void __cdecl free(void *);
int __cdecl fprintf(void *, const char *, ...);
int __cdecl fwprintf(void *, const lr_wchar_t *, ...);
SLOT int __cdecl vfprintf(void *, const char *, __builtin_va_list);
SLOT int __cdecl vfwprintf(void *, const lr_wchar_t *, __builtin_va_list);
SLOT int __cdecl memmove_s(void *, lr_size_t, const void *, lr_size_t);
SLOT void __cdecl _lock_file(void *);
SLOT void __cdecl _unlock_file(void *);
SLOT long long __cdecl _ftelli64(void *);

long long __cdecl compact_client(void **files, __builtin_va_list a, __builtin_va_list b)
{
    void *p = _aligned_malloc(32, 16);
    void *q = malloc(32);
    if (p && q)
        memmove_s(p, 32, "H5", 3);
    free(q);
    _aligned_free(p);
    for (unsigned i = 0; i < 4; ++i)
        if (lr_stream_use_native_position(files[i]))
            return -1;
    fprintf(files[0], "%s", "H5");
    fwprintf(files[1], L"%ls", L"H5");
    vfprintf(files[2], "%d", a);
    vfwprintf(files[3], L"%d", b);
    _lock_file(files[0]);
    long long value = _ftelli64(files[0]);
    _unlock_file(files[0]);
    for (unsigned i = 0; i < 4; ++i)
        lr_stream_forget(files[i]);
    lr_locale_t locale = _create_locale(LR_LC_ALL, "C");
    if (locale)
        _free_locale(locale);
    _configthreadlocale(0);
    lr_thread_detach();
    return value;
}

void __cdecl compact_owner(void)
{
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
}
