// SPDX-License-Identifier: MIT
#include "owner.hpp"
#include "path_variant.h"
#ifdef LR_P3_LCONV
#include "import_private.h"
#endif

static int narrow(const char *path, unsigned cp, lr_stat64 *out)
{
    Owner<lr_wchar_t, free> wide(lr_decode_path(path, cp));
    return wide.get() ? _wstat64(wide.get(), out) : -1;
}

extern "C" int __cdecl _stat64(const char *path, lr_stat64 *out)
{
    return narrow(path, lr_path_codepage(), out);
}

extern "C" int __cdecl lr_u8stat64(const char *path, lr_stat64 *out)
{
    return narrow(path, 65001, out);
}

extern "C" int __cdecl _stat32(const char *path, lr_stat32 *out)
{
    return lr_status_as<_stat64, lr_project32>(path, out);
}

extern "C" int __cdecl _stat32i64(const char *path, lr_stat32i64 *out)
{
    return lr_status_as<_stat64, lr_project32i64>(path, out);
}

extern "C" int __cdecl _stat64i32(const char *path, lr_stat64i32 *out)
{
    return lr_status_as<_stat64, lr_project64i32>(path, out);
}

#ifdef LR_P3_LCONV
LR_BIND(_stat64i32);
#endif
