// SPDX-License-Identifier: MIT
#include "stdio_private.h"

extern "C" __declspec(dllimport) int __cdecl lr_os_fgetpos(void *, long long *);
extern "C" __declspec(dllimport) int __cdecl lr_os_fsetpos(void *, const long long *);
extern "C" __declspec(dllimport) void __cdecl lr_os_rewind(void *);

/* Keep native cookies opaque. Losing a binary counter does not
   change the positioning contract selected at registration. */
extern "C" int __cdecl fgetpos(void *file, long long *cookie)
{
    if (!file || !cookie) {
        *_errno() = 22;
        return -1;
    }
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return -1;
    if (s->position == LR_NATIVE_POSITION)
        return lr_os_fgetpos(file, cookie);
    long long value = lr_tell_locked(s, file);
    if (value < 0)
        return -1;
    *cookie = value;
    return 0;
}

extern "C" int __cdecl fsetpos(void *file, const long long *cookie)
{
    if (!file || !cookie) {
        *_errno() = 22;
        return -1;
    }
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return -1;
    if (s->position == LR_NATIVE_POSITION)
        return lr_os_fsetpos(file, cookie);
    return lr_seek_binary_locked(s, file, *cookie, 0);
}

extern "C" void __cdecl rewind(void *file)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return;
    lr_os_rewind(file);
    s->read_end = -1;
    s->before_start = 0;
    if (s->position != LR_NATIVE_POSITION)
        s->position = lr_os_ftell(file) == 0 ? 0 : -1;
}

LR_BIND(fgetpos);
LR_BIND(fsetpos);
LR_BIND(rewind);
