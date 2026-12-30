// SPDX-License-Identifier: MIT
#include "stdio_private.h"

__declspec(dllimport) unsigned short __cdecl lr_os_fgetwc(void *);
__declspec(dllimport) unsigned short __cdecl lr_os_fputwc(lr_wchar_t, void *);
__declspec(dllimport) unsigned short __cdecl lr_os_ungetwc(unsigned short, void *);

#include "stdio_char.inc"

CHARACTER(fgetwc, unsigned short, (void *file), (file), 0xffff, 2, 1)
CHARACTER(ungetwc, unsigned short, (unsigned short ch, void *file), (ch, file), 0xffff, -2, 1)
LINE(fgetws, lr_wchar_t, lr_os_fgetwc, 0xffff)

static unsigned short write_unit(lr_stream *s, lr_wchar_t ch)
{
    /* A return of 0xffff cannot tell us how many bytes were written.
       For this unit on tracked binary files use the byte-counting path. */
    if (ch == 0xffff && s->position >= 0) {
        (void)lr_fwrite(&ch, 1, sizeof(ch), s);
        return 0xffff;
    }
    unsigned short value = lr_os_fputwc(ch, s->file);
    if (value != 0xffff)
        lr_stream_advance(s, 2, 0);
    return value;
}

unsigned short __cdecl fputwc(lr_wchar_t ch, void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return 0xffff;
    unsigned short value = write_unit(s, ch);
    release(s);
    return value;
}

int __cdecl fputws(const lr_wchar_t *text, void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return -1;
    while (*text && write_unit(s, *text) != 0xffff)
        ++text;
    release(s);
    return *text ? -1 : 0;
}

LR_BIND(fgetwc);
LR_BIND(fputwc);
LR_BIND(ungetwc);
LR_BIND(fgetws);
LR_BIND(fputws);
