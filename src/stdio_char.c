// SPDX-License-Identifier: MIT
#include "stdio_private.h"

__declspec(dllimport) int __cdecl lr_os_fgetc(void *);
__declspec(dllimport) int __cdecl lr_os_fputc(int, void *);
__declspec(dllimport) int __cdecl lr_os_ungetc(int, void *);

#include "stdio_char.inc"

CHARACTER(fgetc, int, (void *file), (file), -1, 1, 1)
CHARACTER(fputc, int, (int ch, void *file), (ch, file), -1, 1, 0)
CHARACTER(ungetc, int, (int ch, void *file), (ch, file), -1, -1, 1)
LINE(fgets, char, lr_os_fgetc, -1)

int __cdecl getc(void *file)
{
    return fgetc(file);
}

int __cdecl putc(int ch, void *file)
{
    return fputc(ch, file);
}

int __cdecl fputs(const char *text, void *file)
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
