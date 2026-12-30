// SPDX-License-Identifier: MIT
#ifdef LR_H5_NATIVE
#include <wchar.h>
#include <locale.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <io.h>
#include <longreach/gnu_abi.h>
#include <longreach/gnu_lconv.h>
#else
#include <longreach/types.h>
using size_t = lr_size_t;
#ifdef LR_INDIRECT
#define API __declspec(dllimport)
#else
#define API
#endif
extern "C" API size_t __cdecl wcsnlen(const wchar_t *, size_t);
#endif

#ifdef LR_INDIRECT
extern "C" size_t imported_count(const wchar_t *s, size_t limit)
{
    return wcsnlen(s, limit);
}
#else
extern "C" size_t direct_count(const wchar_t *s, size_t limit)
{
    return wcsnlen(s, limit);
}

#ifndef LR_H5_NATIVE
extern "C" size_t imported_count(const wchar_t *, size_t);
extern "C" __declspec(dllimport) int __cdecl puts(const char *);
extern "C" __declspec(dllimport) __declspec(noreturn) void __cdecl exit(int);

extern "C" __declspec(noreturn) void __cdecl h5_wcsnlen_entry()
{
    const wchar_t label[] = {L'A', 0x0411, 0xd83d, 0xde80, 0, L'Z', 0};
    for (size_t bound = 0; bound <= 7; ++bound) {
        size_t expected = bound < 4 ? bound : 4;
        if (direct_count(label, bound) != expected || imported_count(label, bound) != expected)
            exit(1);
    }
    const size_t large = sizeof(size_t) == 8 ? static_cast<size_t>(0x100000001ULL) : 0x80000001u;
    if (direct_count(label, large) != 4 || imported_count(label, large) != 4)
        exit(2);
    exit(puts("Longreach CRT h5_wcsnlen OK") < 0 ? 3 : 0);
}
#endif
#endif
