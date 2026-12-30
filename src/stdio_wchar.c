// SPDX-License-Identifier: MIT
#include "stdio_private.h"

__declspec(dllimport) unsigned short __cdecl lr_os_fgetwc(void *);
__declspec(dllimport) unsigned short __cdecl lr_os_fputwc(lr_wchar_t, void *);
__declspec(dllimport) unsigned short __cdecl lr_os_ungetwc(unsigned short, void *);

#include "stdio_char.inc"

CHARACTER(fgetwc, unsigned short, (void *file), (file), 0xffff, 2, 1)
CHARACTER(ungetwc, unsigned short, (unsigned short ch, void *file), (ch, file), 0xffff, -2, 1)
LINE(fgetws, lr_wchar_t, lr_os_fgetwc, 0xffff)

static int write_unit(lr_stream *s, lr_wchar_t ch, unsigned short *value)
{
    /* The return value of fputwc cannot distinguish a complete 0xffff
       unit from failure. Keep the byte count as a separate status. */
    if (ch == 0xffff && s->position >= 0) {
        *value = 0xffff;
        return lr_fwrite(&ch, 1, sizeof(ch), s) == sizeof(ch);
    }
    *value = lr_os_fputwc(ch, s->file);
    if (*value == 0xffff)
        return 0;
    lr_stream_advance(s, 2, 0);
    return 1;
}

unsigned short __cdecl fputwc(lr_wchar_t ch, void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return 0xffff;
    unsigned short value;
    (void)write_unit(s, ch, &value);
    release(s);
    return value;
}

int __cdecl fputws(const lr_wchar_t *text, void *file)
{
    lr_stream *s = acquire(file);
    if (!s)
        return -1;
    unsigned short value;
    while (*text && write_unit(s, *text, &value))
        ++text;
    release(s);
    return *text ? -1 : 0;
}

LR_BIND(fgetwc);
LR_BIND(fputwc);
LR_BIND(ungetwc);
LR_BIND(fgetws);
LR_BIND(fputws);
