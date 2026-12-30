// SPDX-License-Identifier: MIT
#include "locale_private.h"

__declspec(dllimport) int *__cdecl _errno(void);
__declspec(dllimport) void *__cdecl malloc(lr_size_t);
__declspec(dllimport) void __cdecl free(void *);

lr_locale_t lr_copy_locale(unsigned key)
{
    lr_locale_t locale = malloc(sizeof(*locale));
    if (locale)
        locale->key = key;
    return locale;
}

lr_locale_t __cdecl _create_locale(int category, const char *name)
{
    unsigned key;
    if (!lr_parse_locale(category, name, &key)) {
        *_errno() = 22;
        return 0;
    }
    return lr_copy_locale(key);
}

lr_locale_t __cdecl _wcreate_locale(int category, const lr_wchar_t *name)
{
    char key[LR_LOCALE_INPUT];
    if (name && lr_ascii_name(key, name))
        return _create_locale(category, key);
    *_errno() = 22;
    return 0;
}

void __cdecl _free_locale(lr_locale_t locale)
{
    free(locale);
}
