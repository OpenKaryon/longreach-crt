// SPDX-License-Identifier: MIT
#include "calendar_private.h"

struct lr_tm *__cdecl _gmtime32(const lr_time32_t *seconds)
{
    struct lr_tm *value = lr_borrow_calendar();
    return value && !_gmtime32_s(value, seconds) ? value : 0;
}

struct lr_tm *__cdecl _gmtime64(const lr_time64_t *seconds)
{
    struct lr_tm *value = lr_borrow_calendar();
    return value && !_gmtime64_s(value, seconds) ? value : 0;
}
