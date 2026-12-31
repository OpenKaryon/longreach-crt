// SPDX-License-Identifier: MIT
#ifndef LONGREACH_STDIO_PRIVATE_H
#define LONGREACH_STDIO_PRIVATE_H
#include "stream_private.h"
#include "import_private.h"
#include "owner.hpp"

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllimport) __declspec(noreturn) void __cdecl abort(void);
__declspec(dllimport) int *__cdecl _errno(void);
__declspec(dllimport) long __cdecl lr_os_ftell(void *);

void __cdecl _lock_file(void *file);
void __cdecl _unlock_file(void *file);
lr_size_t __cdecl fwrite(const void *src, lr_size_t size, lr_size_t count, void *file);

static inline lr_stream *acquire(void *file)
{
    lr_stream *s = lr_stream_view(file);
    if (!s || lr_lock_file(s))
        return 0;
    return s;
}

static inline void release(lr_stream *s)
{
    if (lr_unlock_file(s))
        abort();
}

#ifdef __cplusplus
}
using FileLock = Owner<lr_stream, release>;
#endif
#endif
