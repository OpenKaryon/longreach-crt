// SPDX-License-Identifier: MIT
#include <longreach/errors.h>
#include "import_private.h"
#include "parameter_private.h"

extern "C" int __cdecl _get_errno(int *value)
{
    if (!value)
        return lr_bad_argument(22);
    *value = *_errno();
    return 0;
}

extern "C" int __cdecl _set_errno(int value)
{
    *_errno() = value;
    return 0;
}

LR_BIND(_get_errno);
LR_BIND(_set_errno);
