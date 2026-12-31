// SPDX-License-Identifier: MIT
#include <longreach/file_contract.h>
#include <longreach/stat.h>
#include <longreach/find.h>
#include <longreach/utime.h>
#include "import_private.h"

#if LR_FILE_TIME_BITS == 32
/* The MinGW time32 profile uses the old unnumbered spellings for these
   entry points. Other time32 import aliases live in compat_iat.cpp. */
LR_ALIAS(_wstat, _wstat32);
LR_ALIAS(_wfindfirst, _wfindfirst32);
LR_ALIAS(_wfindnext, _wfindnext32);
LR_BIND(_findfirst32i64);
LR_BIND(_findnext32i64);
LR_ALIAS(_wfindfirsti64, _wfindfirst32i64);
LR_ALIAS(_wfindnexti64, _wfindnext32i64);
LR_ALIAS(_fstati64, _fstat32i64);
LR_ALIAS(_wstati64, _wstat32i64);

extern "C" int __cdecl _utime(const char *path, lr_utimbuf32 *stamp)
{
    return _utime32(path, stamp);
}

extern "C" int __cdecl _wutime(const lr_wchar_t *path, lr_utimbuf32 *stamp)
{
    return _wutime32(path, stamp);
}

extern "C" int __cdecl _futime(int fd, lr_utimbuf32 *stamp)
{
    return _futime32(fd, stamp);
}
#endif

#if LR_FILE_OFFSET_BITS == 32
/* Select plain stat by the caller's time width. The 64-bit offset
   profile instead references suffixed import pointers. */
#if LR_FILE_TIME_BITS == 32
extern "C" int __cdecl stat(const char *path, lr_stat32 *record)
{
    return _stat32(path, record);
}
#else
extern "C" int __cdecl stat(const char *path, lr_stat64i32 *record)
{
    return _stat64i32(path, record);
}
#endif

extern "C" __declspec(dllimport) long __cdecl _lseek(int, long, int);
extern "C" int __cdecl fseek(void *, long, int);
extern "C" long __cdecl ftell(void *);

extern "C" long __cdecl lseek(int fd, long offset, int origin)
{
    return _lseek(fd, offset, origin);
}

extern "C" int __cdecl fseeko(void *file, long offset, int origin)
{
    return fseek(file, offset, origin);
}

extern "C" long __cdecl ftello(void *file)
{
    return ftell(file);
}
#endif
