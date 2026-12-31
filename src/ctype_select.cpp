// SPDX-License-Identifier: MIT
#include "locale_private.h"

extern "C" __declspec(dllimport) int *__cdecl _errno(void);

extern "C" const char *__cdecl lr_set_ctype(const char *name)
{
    if (!name)
        return lr_current_ctype()->name;
    unsigned key;
    if (!lr_parse_locale(LR_LC_CTYPE, name, &key)) {
        *_errno() = 22;
        return 0;
    }
    return lr_change_locale(LR_LC_CTYPE, key) ? lr_region_at(key, LR_LC_CTYPE)->name : 0;
}
