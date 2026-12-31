// SPDX-License-Identifier: MIT
#include "stdio_private.h"

extern "C" __declspec(dllimport) int __cdecl lr_os_fflush(void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_fclose(void *);

/* The void interface cannot report a failed acquisition to the caller.
   Never let the next operation proceed under a false assumption of ownership. */
extern "C" void __cdecl _lock_file(void *file)
{
    if (!acquire(file))
        abort();
}

extern "C" void __cdecl _unlock_file(void *file)
{
    lr_stream *s = lr_stream_view(file);
    if (!s)
        abort();
    release(s);
}

extern "C" lr_size_t __cdecl fread(void *dest, lr_size_t size, lr_size_t count, void *file)
{
    lr_stream *s = lr_stream_view(file);
    return s ? lr_fread(dest, size, count, s) : 0;
}

extern "C" lr_size_t __cdecl fwrite(const void *src, lr_size_t size, lr_size_t count, void *file)
{
    lr_stream *s = lr_stream_view(file);
    return s ? lr_fwrite(src, size, count, s) : 0;
}

extern "C" int __cdecl fflush(void *file)
{
    if (!file)
        return lr_os_fflush(0);
    lr_stream *s = lr_stream_view(file);
    return s ? lr_fflush(s) : -1;
}

extern "C" int __cdecl fseek(void *file, long offset, int origin)
{
    lr_stream *s = lr_stream_view(file);
    return s ? lr_fseek(s, offset, origin) : -1;
}

extern "C" long __cdecl ftell(void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return -1;
    long long pos = s->position == LR_NATIVE_POSITION ? lr_os_ftell(file) : lr_tell_locked(s, file);
    release(s);
    if (pos > 2147483647LL) {
        *_errno() = 34;
        return -1;
    }
    return (long)pos;
}

extern "C" int __cdecl _fseeki64(void *file, long long offset, int origin)
{
    lr_stream *s = lr_stream_view(file);
    return s ? lr_fseeki64(s, offset, origin) : -1;
}

extern "C" long long __cdecl _ftelli64(void *file)
{
    lr_stream *s = lr_stream_view(file);
    return s ? lr_ftelli64(s) : -1;
}

extern "C" int __cdecl fseeko64(void *file, long long offset, int origin)
{
    return _fseeki64(file, offset, origin);
}

extern "C" long long __cdecl ftello64(void *file)
{
    return _ftelli64(file);
}

extern "C" int __cdecl fclose(void *file)
{
    /* The caller has already joined all users of the stream. */
    lr_stream_forget(file);
    return lr_os_fclose(file);
}

LR_BIND(_lock_file);
LR_BIND(_unlock_file);
LR_BIND(fread);
LR_BIND(fwrite);
LR_BIND(fflush);
LR_BIND(fseek);
LR_BIND(ftell);
LR_BIND(fclose);
LR_BIND(fseeko64);
LR_BIND(ftello64);
LR_BIND(_fseeki64);
LR_BIND(_ftelli64);
