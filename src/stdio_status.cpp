// SPDX-License-Identifier: MIT
#include "stdio_private.h"

extern "C" __declspec(dllimport) int __cdecl lr_os_feof(void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_ferror(void *);
extern "C" __declspec(dllimport) void __cdecl lr_os_clearerr(void *);

extern "C" int __cdecl feof(void *file)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return 0;
    int eof = lr_os_feof(file);
    return eof;
}

extern "C" int __cdecl ferror(void *file)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return 1;
    int error = lr_os_ferror(file);
    return error;
}

extern "C" void __cdecl clearerr(void *file)
{
    _lock_file(file);
    lr_os_clearerr(file);
    _unlock_file(file);
}

extern "C" void __cdecl setbuf(void *file, char *buffer)
{
    _lock_file(file);
    /* The caller retains the buffer through fclose. This interface
       cannot report a failed mode change. */
    (void)lr_os_setvbuf(file, buffer, buffer ? LR_IOFBF : LR_IONBF,
                        buffer ? LR_BUFSIZ : 0);
    _unlock_file(file);
}

extern "C" int __cdecl setvbuf(void *file, char *buffer, int mode, lr_size_t size)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return -1;
    int rc = lr_os_setvbuf(file, buffer, mode, size);
    return rc;
}

LR_BIND(feof);
LR_BIND(ferror);
LR_BIND(clearerr);
LR_BIND(setbuf);
LR_BIND(setvbuf);
