// SPDX-License-Identifier: MIT
#include "stream_private.h"
#include "owner.hpp"
#include "thread_hooks.h"
#include <longreach/standard.h>

extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);
extern "C" __declspec(dllimport) unsigned long __stdcall GetLastError(void);
extern "C" __declspec(dllimport) void *__stdcall CreateMutexW(void *, int, const lr_wchar_t *);
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
extern "C" __declspec(dllimport) int __stdcall ReleaseMutex(void *);
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void *);
extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);
extern "C" __declspec(dllimport) lr_size_t __cdecl lr_os_fwrite(const void *, lr_size_t, lr_size_t, void *);
extern "C" __declspec(dllimport) lr_size_t __cdecl lr_os_fread(void *, lr_size_t, lr_size_t, void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_fflush(void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_fseek(void *, long, int);
extern "C" __declspec(dllimport) int __cdecl lr_os_fclose(void *);

extern "C" __declspec(dllimport) int __cdecl _close(int);
extern "C" __declspec(dllimport) int __cdecl _read(int, void *, unsigned);
extern "C" __declspec(dllimport) int __cdecl _write(int, const void *, unsigned);
extern "C" __declspec(dllimport) long long __cdecl _lseeki64(int, long long, int);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

static lr_stream *adopt(void *file, int fd)
{
    auto *stream = static_cast<lr_stream *>(malloc(sizeof(lr_stream)));
    if (!stream) {
        *_errno() = 12;
        return 0;
    }
    stream->mutex = CreateMutexW(0, 0, 0);
    if (!stream->mutex) {
        unsigned long error = GetLastError();
        free(stream);
        *_errno() = error == 8 || error == 14 ? 12 : 5;
        return 0;
    }
    stream->file = file;
    stream->fd = fd;
    stream->owned = fd >= 0;
    stream->position = file ? LR_NATIVE_POSITION : -1;
    stream->read_end = -1;
    stream->before_start = 0;
    stream->next = 0;
    __atomic_store_n(&lr_stdio_cleanup, lr_stdio_shutdown, __ATOMIC_RELEASE);
    return stream;
}

/* One lock per opaque FILE address in this linked image. Hold the
   directory guard only for lookup, insertion and removal. Never wait for
   a stream or call the allocator while holding the directory guard. */
static constinit lr_stream *directory = nullptr;
static constinit unsigned char busy = 0;

namespace {
class DirectoryGuard final {
public:
    DirectoryGuard() noexcept {
        while (__atomic_test_and_set(&busy, __ATOMIC_ACQUIRE))
            Sleep(1);
    }
    DirectoryGuard(const DirectoryGuard&) = delete;
    DirectoryGuard& operator=(const DirectoryGuard&) = delete;
    ~DirectoryGuard() noexcept { __atomic_clear(&busy, __ATOMIC_RELEASE); }
};
}

static lr_stream **locate(void *file)
{
    lr_stream **link = &directory;
    while (*link && (*link)->file != file)
        link = &(*link)->next;
    return link;
}

static int dispose(lr_stream *stream)
{
    int released = CloseHandle(stream->mutex);
    free(stream);
    return released ? 0 : -1;
}

extern "C" lr_stream *__cdecl lr_stream_view(void *file)
{
    if (!file)
        return 0;
    {
        DirectoryGuard guard;
        if (auto *existing = *locate(file))
            return existing;
    }
    Owner<lr_stream, dispose> fresh(adopt(file, -1));
    if (!fresh.get())
        return nullptr;
    // Reverse destruction releases the guard before disposing a losing view.
    DirectoryGuard guard;
    if (auto *existing = *locate(file))
        return existing;
    fresh.get()->next = directory;
    directory = fresh.release();
    return directory;
}

static lr_stream *unlink_view(void *file, lr_stream *target)
{
    DirectoryGuard guard;
    lr_stream **link = &directory;
    if (target) {
        while (*link && *link != target)
            link = &(*link)->next;
    } else {
        link = locate(file);
    }
    lr_stream *found = *link;
    if (found)
        *link = found->next;
    return found;
}

constinit lr_stream *lr_standard_channels[3]{};

static unsigned unpublish(lr_stream *stream)
{
    for (unsigned i = 0; i < 3; ++i) {
        lr_stream *expected = stream;
        if (__atomic_compare_exchange_n(&lr_standard_channels[i], &expected, 0, 0,
                                        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
            return i;
    }
    return 3;
}

unsigned lr_stream_detach_file(void *file)
{
    lr_stream *found = file ? unlink_view(file, 0) : 0;
    if (!found)
        return 3;
    unsigned channel = unpublish(found);
    dispose(found);
    return channel;
}

extern "C" int __cdecl lr_stream_use_native_position(void *file)
{
    /* Another image can advance this FILE without touching our view.
       Leave the registry, lock and ownership unchanged. */
    lr_stream *stream = lr_stream_view(file);
    if (!stream || lr_lock_file(stream))
        return -1;
    stream->before_start = 0;
    stream->position = LR_NATIVE_POSITION;
    stream->read_end = -1;
    return lr_unlock_file(stream);
}

extern "C" __declspec(dllimport) int __cdecl _fileno(void *);
extern "C" __declspec(dllimport) __INTPTR_TYPE__ __cdecl _get_osfhandle(int);
extern "C" __declspec(dllimport) unsigned long __stdcall GetFileType(void *);

extern "C" int __cdecl lr_stream_use_binary_position(void *file)
{
    if (!file) {
        *_errno() = 22;
        return -1;
    }
    lr_stream *stream = lr_stream_view(file);
    if (!stream)
        return -1;
    if (lr_lock_file(stream)) {
        *_errno() = 5;
        return -1;
    }
    int status = -1;
    long long previous = stream->position, read_end = stream->read_end;
    long long before_start = stream->before_start;
    int fd = _fileno(file);
    __INTPTR_TYPE__ handle = fd < 0 ? -1 : _get_osfhandle(fd);
    if (handle != -1 && handle != -2 && handle) {
        unsigned long type = GetFileType((void *)handle);
        if (type != 1) {
            unsigned long error = type ? 0 : GetLastError();
            /* An inapplicable type differs from a failed native query. */
            *_errno() = error ? (error == 6 ? 9 : 5) : 29;
        } else {
            long long position = _lseeki64(fd, 0, 1);
            if (position >= 0) {
                stream->before_start = 0;
                stream->position = position;
                stream->read_end = -1;
                status = 0;
            }
        }
    } else {
        *_errno() = 9;
    }
    if (lr_unlock_file(stream)) {
        stream->before_start = before_start;
        stream->position = previous;
        stream->read_end = read_end;
        *_errno() = 5;
        return -1;
    }
    return status;
}

extern "C" void __cdecl lr_stream_forget(void *file)
{
    (void)lr_stream_detach_file(file);
}

extern "C" int __cdecl lr_close_standard_files(void)
{
    int result = 0;
    for (unsigned i = 0; i < 3; ++i) {
        lr_stream *s = __atomic_exchange_n(&lr_standard_channels[i], 0, __ATOMIC_ACQ_REL);
        if (s && lr_fclose(s))
            result = -1;
    }
    return result;
}

static int close_detached(lr_stream *stream)
{
    int status = stream->file ? lr_os_fclose(stream->file) : _close(stream->fd);
    return dispose(stream) ? -1 : status;
}

extern "C" void __cdecl lr_stdio_shutdown(void)
{
    (void)lr_close_standard_files();
    lr_stream *entry;
    {
        DirectoryGuard guard;
        entry = directory;
        directory = nullptr;
    }
    while (entry) {
        lr_stream *next = entry->next;
        if (entry->owned)
            (void)close_detached(entry);
        else
            dispose(entry);
        entry = next;
    }
}

extern "C" lr_stream *__cdecl lr_stream_adopt(void *file)
{
    /* Adoption requires exclusive ownership, even for an existing view. */
    lr_stream *stream = lr_stream_view(file);
    if (stream)
        stream->owned = 1;
    return stream;
}

static void insert_owned(lr_stream *stream)
{
    DirectoryGuard guard;
    stream->next = directory;
    directory = stream;
}

lr_stream *lr_stream_reserve(void)
{
    return adopt(0, -1);
}

void lr_stream_commit(lr_stream *pending, void *file)
{
    if (!file) {
        dispose(pending);
        return;
    }
    /* A fresh native FILE has no other users until the caller returns. */
    pending->file = file;
    pending->owned = 1;
    insert_owned(pending);
}

extern "C" lr_stream *__cdecl lr_stream_adopt_fd(int fd)
{
    lr_stream *stream = fd >= 0 ? adopt(0, fd) : 0;
    if (stream)
        insert_owned(stream);
    return stream;
}

extern "C" long long __cdecl lr_seek_fd(lr_stream *stream, long long offset, int origin)
{
    if (stream->file) {
        *_errno() = 22;
        return -1;
    }
    if (lr_lock_file(stream))
        return -1;
    Owner<lr_stream, lr_unlock_file> lock(stream);
    long long absolute = _lseeki64(stream->fd, offset, origin);
    return absolute;
}

static lr_size_t transfer(int fd, void *dest, const void *source, lr_size_t size, lr_size_t count)
{
    lr_size_t length;
    if (!size || !count)
        return 0;
    if (__builtin_mul_overflow(size, count, &length)) {
        *_errno() = 22;
        return 0;
    }
    lr_size_t done = 0;
    while (done < length) {
        lr_size_t remaining = length - done;
        unsigned chunk = remaining > 1048576 ? 1048576 : (unsigned)remaining;
        int n = source ? _write(fd, (const unsigned char *)source + done, chunk)
                       : _read(fd, (unsigned char *)dest + done, chunk);
        if (n <= 0)
            break;
        done += (unsigned)n;
    }
    return done / size;
}

extern "C" int __cdecl lr_lock_file(lr_stream *stream)
{
    unsigned long status = WaitForSingleObject(stream->mutex, ~0UL);
    if (status == 0x80) {
        /* An abandoned mutex transfers ownership, but stream state is unknown. */
        ReleaseMutex(stream->mutex);
        return -1;
    }
    return status == 0 ? 0 : -1;
}

extern "C" int __cdecl lr_unlock_file(lr_stream *stream)
{
    return ReleaseMutex(stream->mutex) ? 0 : -1;
}

static lr_size_t stream_io(lr_stream *stream, void *dest, const void *src,
                           lr_size_t size, lr_size_t count)
{
    if (!size || !count || lr_lock_file(stream))
        return 0;
    Owner<lr_stream, lr_unlock_file> lock(stream);
    lr_size_t items;
    if (!stream->file) {
        items = transfer(stream->fd, dest, src, size, count);
    } else if (stream->position == LR_NATIVE_POSITION) {
        items = src ? lr_os_fwrite(src, size, count, stream->file)
                    : lr_os_fread(dest, size, count, stream->file);
    } else {
        lr_size_t length;
        if (__builtin_mul_overflow(size, count, &length)) {
            *_errno() = 22;
            items = 0;
        } else {
            lr_size_t bytes = src ? lr_os_fwrite(src, 1, length, stream->file)
                                  : lr_os_fread(dest, 1, length, stream->file);
            items = bytes / size;
            lr_stream_advance(stream, (long long)bytes, !src && bytes == length);
        }
    }
    return items;
}

extern "C" lr_size_t __cdecl lr_fwrite(const void *data, lr_size_t size, lr_size_t count, lr_stream *stream)
{
    return stream_io(stream, 0, data, size, count);
}

extern "C" lr_size_t __cdecl lr_fread(void *data, lr_size_t size, lr_size_t count, lr_stream *stream)
{
    return stream_io(stream, data, 0, size, count);
}

extern "C" int __cdecl lr_fseek(lr_stream *stream, long offset, int origin)
{
    if (lr_lock_file(stream))
        return -1;
    Owner<lr_stream, lr_unlock_file> lock(stream);
    int status;
    if (!stream->file)
        status = _lseeki64(stream->fd, offset, origin) < 0 ? -1 : 0;
    else if (stream->position != LR_NATIVE_POSITION)
        status = lr_seek_binary_locked(stream, stream->file, offset, origin);
    else
        status = lr_os_fseek(stream->file, offset, origin);
    return status;
}

extern "C" int __cdecl lr_fflush(lr_stream *stream)
{
    if (lr_lock_file(stream))
        return -1;
    Owner<lr_stream, lr_unlock_file> lock(stream);
    int status = 0;
    // Recover the logical input cursor before discarding read-ahead.
    // A previous read_end cannot be trusted once the counter is lost.
    if (stream->position == -1 && stream->read_end != -1)
        status = lr_seek_binary_locked(stream, stream->file, 0, 1);
    else if (stream->read_end >= 0)
        status = lr_seek_binary_locked(stream, stream->file, stream->read_end, 0);
    else if (stream->file)
        status = lr_os_fflush(stream->file);
    return status;
}

extern "C" int __cdecl lr_fclose(lr_stream *stream)
{
    /* Remove before the native close can recycle this FILE address. */
    unlink_view(0, stream);
    unpublish(stream);
    return close_detached(stream);
}
