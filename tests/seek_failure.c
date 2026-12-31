// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>
#include "../include/longreach/stream.h"
#include "../src/stream_private.h"

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl native_seek(void *, long, int);
OS long __cdecl native_tell(void *);
OS lr_size_t __cdecl fwrite(const void *, lr_size_t, lr_size_t, void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl _fseeki64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);

static int exercise(int adapted)
{
    void *file = tmpfile();
    if (!file || (adapted && lr_stream_use_binary_position(file)) ||
        fwrite("abcdef", 1, 6, file) != 6)
        return 1;
    if (adapted ? _fseeki64(file, 1, 0) : native_seek(file, 1, 0))
        return 2;
    if (adapted == 2) {
        // Model the lost counter after a failed rewind. Leave the native
        // read buffer live so the raw descriptor points past byte one.
        char first;
        if (_fseeki64(file, 0, 0) || fread(&first, 1, 1, file) != 1 || first != 'a')
            return 5;
        lr_stream *view = lr_stream_view(file);
        if (!view) return 6;
        view->position = -1;
        if (_ftelli64(file) != 1) return 7;
    }
    int status = adapted ? _fseeki64(file, -100, 2) : native_seek(file, -100, 2);
    long long position = adapted ? _ftelli64(file) : native_tell(file);
    char ch;
    int failed = status != -1 || position != 1 || fread(&ch, 1, 1, file) != 1 || ch != 'b';
    lr_stream_forget(file);
    if (native_close(file))
        return 3;
    return failed ? 4 : 0;
}

__declspec(noreturn) void __cdecl seek_failure_entry(void)
{
    int native = exercise(0);
    int adapted = exercise(1);
    if (!adapted) adapted = exercise(2);
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!native && !adapted && puts("Longreach CRT failed seek position OK") < 0)
        exit(10);
    exit(native ? 20 + native : adapted);
}
