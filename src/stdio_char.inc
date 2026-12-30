// SPDX-License-Identifier: MIT
/* Character and line templates for the narrow and wide members.
   Count bytes only for a tracked binary cursor. */
__declspec(dllimport) int __cdecl lr_os_ferror(void *);
__declspec(dllimport) int __cdecl lr_os_feof(void *);

__declspec(dllimport) int __cdecl _fileno(void *);
__declspec(dllimport) long long __cdecl _lseeki64(int, long long, int);

static inline void finish_input(lr_stream *s, int wide)
{
    s->read_end = -1;
    if (!wide || s->position < 0)
        return;

    /* A complete 0xffff unit also returns WEOF on Windows. The
       descriptor may already be at the end of the read-ahead buffer. */
    if (!lr_os_feof(s->file) && !lr_os_ferror(s->file)) {
        lr_stream_advance(s, 2, 1);
        return;
    }

    /* A binary wide read may consume one last byte without producing
       a unit. The native FILE owns the EOF and error indicators. Only
       accept the exact one-byte gap, never arbitrary read-ahead. */
    int saved = *_errno();
    int fd = _fileno(s->file);
    long long next = fd < 0 ? -1 : _lseeki64(fd, 0, 1);
    if (next > 0 && next - 1 == s->position)
        s->position = next;
    *_errno() = saved;
}

#define CHARACTER(name, result, args, call, failure, bytes, input) \
    result __cdecl name args \
    { \
        lr_stream *s = acquire(file); \
        if (!s) \
            return failure; \
        result value = lr_os_##name call; \
        if (value != failure) \
            lr_stream_advance(s, bytes, input); \
        else if ((input) && (bytes) > 0) \
            finish_input(s, (bytes) == 2); \
        release(s); \
        return value; \
    }

#define LINE(name, unit, get, failure) \
    unit *__cdecl name(unit *out, int count, void *file) \
    { \
        if (!out || count <= 0) { \
            *_errno() = 22; \
            return 0; \
        } \
        lr_stream *s = acquire(file); \
        if (!s) \
            return 0; \
        int n = 0, ok = 1, drained = 0; \
        while (n < count - 1) { \
            int ch = get(file); \
            if (ch == failure && !(sizeof(unit) == 2 && s->position >= 0 && \
                                   !lr_os_feof(file) && !lr_os_ferror(file))) { \
                drained = 1; \
                ok = n && !lr_os_ferror(file); \
                break; \
            } \
            out[n++] = (unit)ch; \
            if (ch == '\n') \
                break; \
        } \
        if (ok) \
            out[n] = 0; \
        if (count > 1) \
            lr_stream_advance(s, n * (long long)sizeof(unit), !drained); \
        if (drained && sizeof(unit) == 2) \
            finish_input(s, 1); \
        release(s); \
        return ok ? out : 0; \
    }
