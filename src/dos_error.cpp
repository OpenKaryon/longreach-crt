// SPDX-License-Identifier: MIT
#include <longreach/errors.h>
#include "import_private.h"
#include "parameter_private.h"

extern "C" __declspec(dllimport) unsigned long *__cdecl __doserrno(void);

extern "C" int __cdecl _get_doserrno(unsigned long *value)
{
    if (!value)
        return lr_bad_argument(22);
    *value = *__doserrno();
    return 0;
}

extern "C" int __cdecl _set_doserrno(unsigned long value)
{
    *__doserrno() = value;
    return 0;
}

LR_BIND(_get_doserrno);
LR_BIND(_set_doserrno);
