// SPDX-License-Identifier: MIT
#include "locale_private.h"

extern "C" __declspec(dllimport) char *__cdecl lr_os_setlocale(int, const char *);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);

extern "C" lr_locale_t __cdecl _get_current_locale(void)
{
    /* The host serializes native process-locale changes. A snapshot of
       an unsupported native selection must fail without a C fallback. */
    unsigned key = 0;
    for (int category = LR_LC_COLLATE; category <= LR_LC_TIME; ++category) {
        unsigned part;
        const char *name = lr_os_setlocale(category, 0);
        if (!name || !lr_parse_locale(category, name, &part)) {
            *_errno() = 22;
            return 0;
        }
        key |= part;
    }
    lr_locale_t locale = lr_copy_locale(key);
    if (!locale)
        *_errno() = 12;
    return locale;
}
