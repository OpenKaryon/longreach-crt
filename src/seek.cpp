// SPDX-License-Identifier: MIT
#include "stream_private.h"
#include "owner.hpp"

extern "C" __declspec(dllimport) int __cdecl lr_os_fseek(void *, long, int);
extern "C" __declspec(dllimport) long __cdecl lr_os_ftell(void *);
extern "C" __declspec(dllimport) int __cdecl _fileno(void *);
extern "C" __declspec(dllimport) long long __cdecl _lseeki64(int, long long, int);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

long long lr_tell_locked(lr_stream *s, void *file)
{
    if (s->position >= 0)
        return s->position;
    int fd = _fileno(file);
    long long physical = fd < 0 ? -1 : _lseeki64(fd, 0, 1);
    if (physical < 0)
        return -1;
    if (physical > 2147483647LL) {
        /* No reliable way to recover a buffered 64-bit position that
           originated outside this adapter. Never return the low word. */
        *_errno() = 34;
        return -1;
    }
    int saved = *_errno();
    *_errno() = 0;
    long logical = lr_os_ftell(file);
    if (logical < 0) {
        // Native ftell can wrap while buffered output crosses LONG_MAX,
        // even though the descriptor itself still fits in a signed long.
        if (logical != -1 || !*_errno())
            *_errno() = 34;
        return -1;
    }
    *_errno() = saved;
    return logical;
}

int lr_seek_binary_locked(lr_stream *s, void *file, long long offset, int origin)
{
    if ((unsigned)origin > 2) {
        *_errno() = 22;
        return -1;
    }
    if (!origin && offset < 0) {
        *_errno() = 22;
        return -1;
    }
    // A failed rewind or rollback may have invalidated the counter.
    // Ask FILE for its logical position before discarding buffered input.
    // If even that is unavailable, leave the native cursor untouched.
    long long previous = lr_tell_locked(s, file);
    if (previous < 0)
        return -1;
    if (origin == 1) {
        if (__builtin_add_overflow(previous, offset, &offset)) {
            *_errno() = 34;
            return -1;
        }
        if (offset < 0) {
            *_errno() = 22;
            return -1;
        }
        origin = 0;
    }
    int fd = _fileno(file);
    /* Synchronize the native buffer at an absolute, representable
       position. A relative native fseek may discard high offset bits. */
    if (fd < 0 || lr_os_fseek(file, 0, 0))
        return -1;
    s->before_start = 0;
    s->read_end = -1;
    long long next = _lseeki64(fd, offset, origin);
    if (next < 0) {
        /* The native buffer has already been reset. Recover the known
           logical byte position before returning the original error. */
        int error = *_errno();
        s->position = _lseeki64(fd, previous, 0);
        *_errno() = error;
        return -1;
    }
    s->position = next;
    return 0;
}

extern "C" int __cdecl lr_fseeki64(lr_stream *s, long long offset, int origin)
{
    if (lr_lock_file(s))
        return -1;
    Owner<lr_stream, lr_unlock_file> lock(s);
    int status;
    if (!s->file) {
        status = _lseeki64(s->fd, offset, origin) < 0 ? -1 : 0;
    } else if (s->position == LR_NATIVE_POSITION) {
        /* Only the system FILE understands text offsets, append writes
           and movement performed through a second image. */
        if (offset < -2147483648LL || offset > 2147483647LL) {
            *_errno() = 34;
            status = -1;
        } else {
            status = lr_os_fseek(s->file, (long)offset, origin);
        }
    } else {
        status = lr_seek_binary_locked(s, s->file, offset, origin);
    }
    return status;
}

extern "C" long long __cdecl lr_ftelli64(lr_stream *s)
{
    if (lr_lock_file(s))
        return -1;
    Owner<lr_stream, lr_unlock_file> lock(s);
    long long value = s->file ? lr_tell_locked(s, s->file) : _lseeki64(s->fd, 0, 1);
    return value;
}
