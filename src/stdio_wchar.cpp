// SPDX-License-Identifier: MIT
#include "stdio_private.h"

extern "C" __declspec(dllimport) unsigned short __cdecl lr_os_fgetwc(void *);
extern "C" __declspec(dllimport) unsigned short __cdecl lr_os_fputwc(lr_wchar_t, void *);
extern "C" __declspec(dllimport) unsigned short __cdecl lr_os_ungetwc(unsigned short, void *);

#include "stdio_char.inc"

extern "C" unsigned short __cdecl fgetwc(void *file)
{
    return character<2, true, 0xffff, lr_os_fgetwc>(file);
}

extern "C" unsigned short __cdecl ungetwc(unsigned short ch, void *file)
{
    return character<-2, true, 0xffff, lr_os_ungetwc>(file, ch);
}

extern "C" lr_wchar_t *__cdecl fgetws(lr_wchar_t *out, int count, void *file)
{
    return line<lr_os_fgetwc, 0xffff>(out, count, file);
}

static int write_unit(lr_stream *s, lr_wchar_t ch, unsigned short *value)
{
    /* The return value of fputwc cannot distinguish a complete 0xffff
       unit from failure. Keep the byte count as a separate status. */
    if (ch == 0xffff && s->position != LR_NATIVE_POSITION) {
        *value = 0xffff;
        return lr_fwrite(&ch, 1, sizeof(ch), s) == sizeof(ch);
    }
    *value = lr_os_fputwc(ch, s->file);
    if (*value == 0xffff)
        return 0;
    lr_stream_advance(s, 2, 0);
    return 1;
}

extern "C" unsigned short __cdecl fputwc(lr_wchar_t ch, void *file)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return 0xffff;
    unsigned short value;
    (void)write_unit(s, ch, &value);
    return value;
}

extern "C" int __cdecl fputws(const lr_wchar_t *text, void *file)
{
    FileLock lock(acquire(file));
    auto *s = lock.get();
    if (!s)
        return -1;
    unsigned short value;
    while (*text && write_unit(s, *text, &value))
        ++text;
    return *text ? -1 : 0;
}

// MinGW can expand a call to fgetwc/fputwc while taking the address
// still names getwc/putwc. Both spellings must advance the same cursor.
extern "C" unsigned short __cdecl getwc(void *file)
{
    return fgetwc(file);
}

extern "C" unsigned short __cdecl putwc(lr_wchar_t ch, void *file)
{
    return fputwc(ch, file);
}

LR_BIND(getwc);
LR_BIND(putwc);
LR_BIND(fgetwc);
LR_BIND(fputwc);
LR_BIND(ungetwc);
LR_BIND(fgetws);
LR_BIND(fputws);
