// SPDX-License-Identifier: MIT
#ifndef LONGREACH_STREAM_PRIVATE_H
#define LONGREACH_STREAM_PRIVATE_H
#include <longreach/stream.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { LR_IOFBF = 0, LR_IONBF = 4, LR_BUFSIZ = 512 };
__declspec(dllimport) int __cdecl lr_os_setvbuf(void *, char *, int, lr_size_t);

/* Borrowed FILE objects start in native positioning. Explicit binary
   registration captures a disk cursor before I/O. Merely spelling a seek
   with 64 bits never changes an unknown FILE's translation contract. */
enum { LR_NATIVE_POSITION = -2 };
// read_end == -1 means no buffered input. If the binary position was
// lost, a successful read can still leave native read-ahead to discard.
enum { LR_UNKNOWN_READ_END = -2 };

struct lr_stream {
    void *file;
    void *mutex;
    int fd;
    int owned;
    /* Known on fresh binary disk attachment or after a binary seek.
       Route all subsequent cursor changes through this stream. */
    long long position;
    /* Resume point on input flush, before any unconsumed pushback. */
    long long read_end;
    // Successful pushback can precede offset zero. Consume these bytes
    // before advancing the disk cursor again.
    long long before_start;
    struct lr_stream *next;
};
/* A short read has drained the buffer. Do not seek on its next flush,
   since a successful seek would also clear the native EOF indicator. */
static inline void lr_stream_advance(lr_stream *s, long long delta, int buffered_input)
{
    if (s->position == LR_NATIVE_POSITION)
        return;
    if (s->position < 0) {
        s->read_end = buffered_input ? LR_UNKNOWN_READ_END : -1;
        return;
    }
    long long previous = s->position;
    if (__builtin_sub_overflow(delta, s->before_start, &delta) ||
        __builtin_add_overflow(previous, delta, &s->position) ||
        s->position == -__LONG_LONG_MAX__ - 1) {
        s->position = -1;
        s->before_start = 0;
    } else if (s->position < 0) {
        // The native pushback buffer is bounded by the FILE buffer.
        s->before_start = -s->position;
        s->position = 0;
    } else {
        s->before_start = 0;
    }
    if (!buffered_input || s->position < 0) {
        s->read_end = buffered_input ? LR_UNKNOWN_READ_END : -1;
        return;
    }
    if (s->read_end < previous)
        s->read_end = previous;
    if (s->read_end < s->position)
        s->read_end = s->position;
}

extern lr_stream *lr_standard_channels[3];
lr_stream *lr_stream_reserve(void);
void lr_stream_commit(lr_stream *, void *file);
unsigned lr_stream_detach_file(void *file);
// Caller holds the FILE lock. -1 is an unknown binary position, not native mode.
long long lr_tell_locked(lr_stream *, void *);
int lr_seek_binary_locked(lr_stream *, void *, long long, int);

#ifdef __cplusplus
}
#endif
#endif
