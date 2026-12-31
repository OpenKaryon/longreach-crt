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

#ifdef __cplusplus
static_assert(__is_same(fpos_t, long long), "GNU binary cookie type");
static_assert(sizeof(fpos_t) == 8 && alignof(fpos_t) == alignof(long long), "GNU cookie ABI");
#else
_Static_assert(__builtin_types_compatible_p(fpos_t, long long), "GNU binary cookie type");
_Static_assert(sizeof(fpos_t) == 8 && _Alignof(fpos_t) == _Alignof(long long), "GNU cookie ABI");
#endif

#ifdef LR_SDK_ROUTES
// Keep SDK-owned spellings out of the standalone /nodefaultlib link.
#ifdef LR_P3_LCONV
int sdk_status(const char *path, struct stat *out)
{
    return stat(path, out);
}
#endif
#else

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

int file_calls(FILE *file, int fd, const char *path, struct stat *out, fpos_t *cookie)
{
    int result = fstat(fd, out);
#ifndef LR_P3_LCONV
    result += stat(path, out);
#else
    (void)path;
#endif
    result += fseek(file, 0, SEEK_SET) + (int)ftell(file);
    result += fseeko64(file, 0, SEEK_CUR) + (int)ftello64(file);
    result += _fseeki64(file, 0, SEEK_END) + (int)_ftelli64(file);
    result += fgetpos(file, cookie);
    return result + fsetpos(file, cookie);
}

int locale_calls(const char *name)
{
    _locale_t created = _create_locale(LC_ALL, name);
    _locale_t current = _get_current_locale();
    _free_locale(created);
    _free_locale(current);
    return _configthreadlocale(0);
}
#endif

// MinGW 13 calls the kit's *64 functions. MinGW 5 calls system msvcrt.
#if defined(LR_P3_LCONV) != defined(LR_SDK_ROUTES)
double calendar_calls(time_t *time, struct tm *out)
{
    return mktime(out) + (gmtime(time) != NULL) + (localtime(time) != NULL) +
           difftime(*time, 0);
}
#endif
