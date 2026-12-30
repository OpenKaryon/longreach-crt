// SPDX-License-Identifier: MIT
#include "locale_private.h"

lr_locale_t __cdecl _get_current_locale(void)
{
    return lr_copy_locale(lr_current_key());
}
