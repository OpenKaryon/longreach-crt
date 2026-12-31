// SPDX-License-Identifier: MIT
/* Real GNU headers supply the declarations and macro expansions. */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <io.h>
#include <stdio.h>
#include <wchar.h>
#include <locale.h>
#include <time.h>
#include <longreach/gnu_abi.h>
#include <longreach/gnu_lconv.h>
#include <longreach/h5.h>

wint_t (__cdecl *read_one)(FILE *) = &getwc;
wint_t (__cdecl *write_one)(wchar_t, FILE *) = &putwc;

int status_calls(FILE *file, const wchar_t *wide, const char *path, int fd)
{
    struct _stat s;
    return _wstat(wide, &s) + _stat(path, &s) + _fstat(fd, &s) +
           getwc(file) + putwc(L'A', file);
}
