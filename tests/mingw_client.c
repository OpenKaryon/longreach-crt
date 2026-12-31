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

#if __LDBL_MANT_DIG__ != 64 || __LDBL_MAX_EXP__ != 16384
#error Expected the GNU x87 long double format
#endif
#ifdef __cplusplus
static_assert(sizeof(long double) == (sizeof(void *) == 4 ? 12 : 16), "GNU long double size");
#else
_Static_assert(sizeof(long double) == (sizeof(void *) == 4 ? 12 : 16), "GNU long double size");
#endif

int search_calls(const char *path, const wchar_t *wide, struct _finddata_t *a,
                 struct _wfinddata_t *b, struct _finddatai64_t *c, struct _wfinddatai64_t *d)
{
    intptr_t h = _findfirst(path, a);
    int status = _findnext(h, a);
    status += _findclose(h);
    h = _wfindfirst(wide, b);
    status += _wfindnext(h, b);
    status += _findclose(h);
    h = _findfirsti64(path, c);
    status += _findnexti64(h, c);
    status += _findclose(h);
    h = _wfindfirsti64(wide, d);
    status += _wfindnexti64(h, d);
    return status + _findclose(h);
}
