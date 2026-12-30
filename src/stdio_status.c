// SPDX-License-Identifier: MIT
#include "stdio_private.h"

__declspec(dllimport) int __cdecl lr_os_feof(void *);
__declspec(dllimport) int __cdecl lr_os_ferror(void *);
__declspec(dllimport) void __cdecl lr_os_clearerr(void *);

int __cdecl feof(void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return 0;
    int eof = lr_os_feof(file);
    release(s);
    return eof;
}

int __cdecl ferror(void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return 1;
    int error = lr_os_ferror(file);
    release(s);
    return error;
}

void __cdecl clearerr(void *file)
{
    _lock_file(file);
    lr_os_clearerr(file);
    _unlock_file(file);
}

void __cdecl setbuf(void *file, char *buffer)
{
    _lock_file(file);
    /* The caller retains the buffer through fclose. This interface
       cannot report a failed mode change. */
    (void)lr_os_setvbuf(file, buffer, buffer ? LR_IOFBF : LR_IONBF,
                        buffer ? LR_BUFSIZ : 0);
    _unlock_file(file);
}

int __cdecl setvbuf(void *file, char *buffer, int mode, lr_size_t size)
{
    lr_stream *s = acquire(file);
    if (!s)
        return -1;
    int rc = lr_os_setvbuf(file, buffer, mode, size);
    release(s);
    return rc;
}

LR_BIND(feof);
LR_BIND(ferror);
LR_BIND(clearerr);
LR_BIND(setbuf);
LR_BIND(setvbuf);
