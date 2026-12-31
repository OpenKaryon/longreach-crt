// SPDX-License-Identifier: MIT
#include "calendar_private.h"

extern "C" lr_tm *__cdecl _localtime32(const lr_time32_t *seconds)
{
    lr_tm *value = lr_borrow_calendar();
    return value && !_localtime32_s(value, seconds) ? value : 0;
}

extern "C" lr_tm *__cdecl _localtime64(const lr_time64_t *seconds)
{
    lr_tm *value = lr_borrow_calendar();
    return value && !_localtime64_s(value, seconds) ? value : 0;
}
