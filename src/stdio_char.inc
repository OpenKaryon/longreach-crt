// SPDX-License-Identifier: MIT
/* Character and line templates for the narrow and wide members.
   Count bytes only for a tracked binary cursor. */
extern "C" __declspec(dllimport) int __cdecl lr_os_ferror(void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_feof(void *);

extern "C" __declspec(dllimport) int __cdecl _fileno(void *);
extern "C" __declspec(dllimport) long long __cdecl _lseeki64(int, long long, int);

static inline void finish_input(lr_stream *s, int wide)
{
    s->read_end = -1;
    if (!wide || s->position == LR_NATIVE_POSITION)
        return;

    /* A complete 0xffff unit also returns WEOF on Windows. The
       descriptor may already be at the end of the read-ahead buffer. */
    if (!lr_os_feof(s->file) && !lr_os_ferror(s->file)) {
        lr_stream_advance(s, 2, 1);
        return;
    }

    // An unknown binary cursor gives no baseline for measuring a gap.
    if (s->position < 0)
        return;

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

template<int Bytes, bool Input, auto Failure, auto Operation, class... Args>
static auto character(void *file, Args... args) -> decltype(Operation(args..., file))
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return Failure;
    auto value = Operation(args..., file);
    if (value != Failure)
        lr_stream_advance(s, Bytes, Input);
    else if constexpr (Input && Bytes > 0)
        finish_input(s, Bytes == 2);
    return value;
}

template<auto Get, int Failure, class Unit>
static Unit *line(Unit *out, int count, void *file)
{
    if (!out || count <= 0) {
        *_errno() = 22;
        return nullptr;
    }
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return nullptr;
    int n = 0;
    bool ok = true, drained = false;
    while (n < count - 1) {
        const int ch = Get(file);
        if (ch == Failure && !(sizeof(Unit) == 2 && s->position != LR_NATIVE_POSITION &&
                               !lr_os_feof(file) && !lr_os_ferror(file))) {
            drained = true;
            ok = n && !lr_os_ferror(file);
            break;
        }
        out[n++] = static_cast<Unit>(ch);
        if (ch == '\n')
            break;
    }
    if (ok)
        out[n] = 0;
    if (count > 1)
        lr_stream_advance(s, n * static_cast<long long>(sizeof(Unit)), !drained);
    if (drained && sizeof(Unit) == 2)
        finish_input(s, true);
    return ok ? out : nullptr;
}
