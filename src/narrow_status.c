// SPDX-License-Identifier: MIT
#include "path_variant.h"

static int narrow(const char *path, unsigned cp, struct lr_stat64 *out)
{
    lr_wchar_t *wide = lr_decode_path(path, cp);
    if (!wide)
        return -1;
    int rc = _wstat64(wide, out);
    free(wide);
    return rc;
}

int __cdecl _stat64(const char *path, struct lr_stat64 *out)
{
    return narrow(path, lr_path_codepage(), out);
}

int __cdecl lr_u8stat64(const char *path, struct lr_stat64 *out)
{
    return narrow(path, 65001, out);
}

LR_PATH_VARIANT(_stat, char, 32)
LR_PATH_VARIANT(_stat, char, 32i64)
LR_PATH_VARIANT(_stat, char, 64i32)
