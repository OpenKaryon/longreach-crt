// SPDX-License-Identifier: MIT
#include <longreach/stat.h>
#include <longreach/utime.h>
#include <longreach/find.h>
#include "import_private.h"

/* Only the default GNU i686 and time32 clients use the legacy spellings.
   A time64 i686 image must keep its 32-bit record variants explicit. */
#if defined(__MINGW32__) && defined(__i386__) && (!defined(LR_FILE_TIME_BITS) || LR_FILE_TIME_BITS == 32)
LR_ALIAS(_findfirst, _findfirst32);
LR_ALIAS(_findnext, _findnext32);
LR_ALIAS(_fstat, _fstat32);
LR_ALIAS(_stat, _stat32);
LR_ALIAS(_stati64, _stat32i64);
#else
LR_BIND(_findfirst32);
LR_BIND(_findnext32);
LR_BIND(_fstat32);
LR_BIND(_stat32);
LR_BIND(_stat32i64);
#endif

LR_BIND(_filelengthi64);
LR_BIND(_findclose);
LR_BIND(_findfirst64);
LR_BIND(_findnext64);
LR_BIND(_wfindfirst64);
LR_BIND(_wfindnext64);
LR_BIND(_fstat64);
LR_BIND(_stat64);
LR_BIND(_wstat64);
LR_BIND(_utime32);
LR_BIND(_utime64);
LR_BIND(_futime64);
LR_BIND(_wutime64);
