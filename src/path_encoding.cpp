// SPDX-License-Identifier: MIT
#include "file_private.h"
#include "locale_private.h"

extern "C" __declspec(dllimport) int __stdcall MultiByteToWideChar(
    unsigned, unsigned long, const char *, int, lr_wchar_t *, int);

unsigned lr_path_codepage(void)
{
    /* Zero selects CP_ACP when CTYPE has no explicit Windows code page. */
    return lr_current_ctype()->cp;
}

lr_wchar_t *lr_decode_path(const char *path, unsigned cp)
{
    if (!path) {
        lr_file_invalid(22);
        return 0;
    }
    int count = MultiByteToWideChar(cp, 8, path, -1, 0, 0);
    if (!count || count > 32768) {
        lr_file_error(count ? 38 : 42);
        return 0;
    }
    auto *wide = static_cast<lr_wchar_t *>(malloc((lr_size_t)count * sizeof(lr_wchar_t)));
    if (!wide) {
        lr_file_error(12);
        return 0;
    }
    if (MultiByteToWideChar(cp, 8, path, -1, wide, count) == count)
        return wide;
    free(wide);
    lr_file_error(42);
    return 0;
}
