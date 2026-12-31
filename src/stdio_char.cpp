// SPDX-License-Identifier: MIT
#include "stdio_private.h"

extern "C" __declspec(dllimport) int __cdecl lr_os_fgetc(void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_fputc(int, void *);
extern "C" __declspec(dllimport) int __cdecl lr_os_ungetc(int, void *);

#include "stdio_char.inc"

extern "C" int __cdecl fgetc(void *file)
{
    return character<1, true, -1, lr_os_fgetc>(file);
}

extern "C" int __cdecl fputc(int ch, void *file)
{
    return character<1, false, -1, lr_os_fputc>(file, ch);
}

extern "C" int __cdecl ungetc(int ch, void *file)
{
    return character<-1, true, -1, lr_os_ungetc>(file, ch);
}

extern "C" char *__cdecl fgets(char *out, int count, void *file)
{
    return line<lr_os_fgetc, -1>(out, count, file);
}

extern "C" int __cdecl getc(void *file)
{
    return fgetc(file);
}

extern "C" int __cdecl putc(int ch, void *file)
{
    return fputc(ch, file);
}

extern "C" int __cdecl fputs(const char *text, void *file)
{
    lr_size_t n = 0;
    while (text[n])
        ++n;
    return fwrite(text, 1, n, file) == n ? 0 : -1;
}

LR_BIND(fgetc);
LR_BIND(getc);
LR_BIND(fputc);
LR_BIND(putc);
LR_BIND(ungetc);
LR_BIND(fgets);
LR_BIND(fputs);
