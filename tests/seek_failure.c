// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>
#include "../include/longreach/stream.h"
#include "../src/stream_private.h"

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int *__cdecl _errno(void);
OS int __cdecl puts(const char *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl native_seek(void *, long, int);
OS long __cdecl native_tell(void *);
OS lr_size_t __cdecl fwrite(const void *, lr_size_t, lr_size_t, void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl _fseeki64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);

OS int __cdecl fflush(void *);
OS int __cdecl fgetc(void *);
OS int __cdecl ungetc(int, void *);
OS int __cdecl native_get(void *);
OS int __cdecl native_unget(int, void *);
OS int __cdecl feof(void *);
OS int __cdecl fseek(void *, long, int);
OS long __cdecl ftell(void *);
OS int __cdecl fgetpos(void *, long long *);
OS int __cdecl fsetpos(void *, const long long *);
OS int __cdecl fputws(const lr_wchar_t *, void *);

OS lr_wchar_t *__cdecl fgetws(lr_wchar_t *, int, void *);
OS unsigned short __cdecl fgetwc(void *);
OS int __cdecl native_error(void *);

// Inject a lost counter immediately before each operation. A successful
// seek in between would silently restore tracking and mask the defect.
static int unknown_wide(void *file)
{
    if (lr_stream_use_binary_position(file)) return 60;
    lr_stream *view = lr_stream_view(file);
    if (!view) return 61;
    lr_wchar_t units[4];
    view->position = -1;
    if (fputws(L"A\uffffB", file) < 0 || native_error(file) || fflush(file) ||
        _ftelli64(file) != 6 || fseek(file, 0, 0) || fread(units, 2, 3, file) != 3 ||
        units[0] != 'A' || units[1] != 0xffff || units[2] != 'B') return 62;

    if (fseek(file, 0, 0) || fwrite(L"A\uffffBZ", 2, 4, file) != 4 ||
        fseek(file, 0, 0)) return 63;
    view->position = -1;
    units[0] = units[1] = units[2] = units[3] = 1;
    if (fgetws(units, 4, file) != units || units[0] != 'A' || units[1] != 0xffff ||
        units[2] != 'B' || units[3] || feof(file) || native_error(file) ||
        _ftelli64(file) != 6 || fflush(file) || _ftelli64(file) != 6 ||
        fgetwc(file) != 'Z') return 64;

    if (fseek(file, 2, 0)) return 65;
    view->position = -1;
    if (fgetwc(file) != 0xffff || feof(file) || native_error(file) ||
        view->read_end != LR_UNKNOWN_READ_END || _ftelli64(file) != 4 ||
        fflush(file) || _ftelli64(file) != 4 || fgetwc(file) != 'B' ||
        fgetwc(file) != 'Z') return 66;
    view->position = -1;
    if (fgetwc(file) != 0xffff || !feof(file) || native_error(file) ||
        fflush(file) || !feof(file)) return 67;
    return 0;
}

static int recover(void *file)
{
    if (lr_stream_use_binary_position(file)) return 31;
    lr_stream *view = lr_stream_view(file);
    long long start = -1;
    if (!view || fgetpos(file, &start) || start) return 32;
    for (int i = 0; i < 2; ++i) {
        char first;
        if (fwrite("abcdef", 1, 6, file) != 6 || _fseeki64(file, 0, 0) ||
            fread(&first, 1, 1, file) != 1 || first != 'a') return 33;
        view->position = -1; // Lost counter with live read-ahead.
        long long cookie = -1;
        if (ftell(file) != 1 || fgetpos(file, &cookie) || cookie != 1) return 34;
        if (i ? fsetpos(file, &start) : fseek(file, 0, 0)) return 35;
        if (view->position || fputws(L"A\uffffB", file) < 0 || _ftelli64(file) != 6)
            return 36;
        if (fseek(file, 0, 0)) return 37;
    }
    if (fwrite("abcdef", 1, 6, file) != 6) return 41;
    for (int i = 0; i < 4; ++i) {
        if (fseek(file, 0, 0) || fgetc(file) != 'a') return 42;
        view->position = -1;
        if (i & 1) view->read_end = -1;
        char byte;
        if (i < 2) {
            if (fread(&byte, 1, 1, file) != 1 || byte != 'b') return 43;
        } else if (fgetc(file) != 'b') return 44;
        if (_ftelli64(file) != 2 || fflush(file) || _ftelli64(file) != 2 ||
            fgetc(file) != 'c') return 45;
    }
    // A short read drains the buffer. Flushing must preserve EOF.
    view->position = -1;
    char tail[5];
    if (fread(tail, 1, 5, file) != 3 || !feof(file) || fflush(file) ||
        !feof(file)) return 46;
    // A native long cannot safely recover this cursor. Leave both the
    // output cookie and the descriptor unchanged on failure.
    if (_fseeki64(file, 5368709137LL, 0)) return 38;
    view->position = -1;
    view->read_end = 1;
    if (fflush(file) != -1 || *_errno() != 34 || view->read_end != 1) return 47;
    long long saved = -9;
    if (ftell(file) != -1 || *_errno() != 34 ||
        fgetpos(file, &saved) != -1 || *_errno() != 34 || saved != -9 ||
        fseek(file, 0, 0) != -1 || *_errno() != 34 ||
        fsetpos(file, &start) != -1 || *_errno() != 34 ||
        _ftelli64(file) != -1 || *_errno() != 34) return 39;
    return 0;
}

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

// Compare stream state separately from the numeric position. A failed
// SEEK_END can discard pushback and clear EOF even in the native CRT.
static int buffered_state(int adapted, int at_end)
{
    void *file = tmpfile();
    if (!file || (adapted && lr_stream_use_binary_position(file)) ||
        fwrite("abcdef", 1, 6, file) != 6 ||
        (adapted ? _fseeki64(file, 0, 0) : native_seek(file, 0, 0)))
        return 50;
    int (*get)(void *) = adapted ? fgetc : native_get;
    if (at_end) {
        for (int c = 'a'; c <= 'f'; ++c)
            if (get(file) != c) return 51;
        if (get(file) != -1 || !feof(file)) return 52;
    } else if (get(file) != 'a' ||
               (adapted ? ungetc('X', file) : native_unget('X', file)) != 'X') {
        return 53;
    }
    int rc = adapted ? _fseeki64(file, -100, 2) : native_seek(file, -100, 2);
    int end = feof(file);
    long long pos = adapted ? _ftelli64(file) : native_tell(file);
    int next = get(file);
    lr_stream_forget(file);
    if (native_close(file) || rc != -1 || end || next == 'X') return 54;
    if (adapted && (pos != (at_end ? 6 : 0) || next != (at_end ? -1 : 'a')))
        return 55;
    return 0;
}

__declspec(noreturn) void __cdecl seek_failure_entry(void)
{
    int native = exercise(0);
    int adapted = exercise(1);
    if (!adapted) adapted = exercise(2);
    for (int end = 0; end < 2; ++end) {
        if (!native) native = buffered_state(0, end);
        if (!adapted) adapted = buffered_state(1, end);
    }
    if (!adapted) {
        void *file = tmpfile();
        if (!file) exit(30);
        adapted = recover(file);
        lr_stream_forget(file);
        if (native_close(file) && !adapted) adapted = 40;
    }
    if (!adapted) {
        void *file = tmpfile();
        if (!file) exit(68);
        adapted = unknown_wide(file);
        lr_stream_forget(file);
        if (native_close(file) && !adapted) adapted = 69;
    }
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!native && !adapted && puts("Longreach CRT failed seek position OK") < 0)
        exit(10);
    exit(native ? 20 + native : adapted);
}
