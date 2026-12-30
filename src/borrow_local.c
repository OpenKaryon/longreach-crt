// SPDX-License-Identifier: MIT
#include "calendar_private.h"

struct lr_tm *__cdecl _localtime32(const lr_time32_t *seconds)
{
    struct lr_tm *value = lr_borrow_calendar();
    return value && !_localtime32_s(value, seconds) ? value : 0;
}

struct lr_tm *__cdecl _localtime64(const lr_time64_t *seconds)
{
    struct lr_tm *value = lr_borrow_calendar();
    return value && !_localtime64_s(value, seconds) ? value : 0;
}
