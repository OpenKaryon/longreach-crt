// SPDX-License-Identifier: MIT
#ifndef LONGREACH_PATH_VARIANT_H
#define LONGREACH_PATH_VARIANT_H
#include "file_private.h"

/* Convert only after the full-width query has succeeded. */
#define LR_PATH_VARIANT(prefix, unit, suffix) \
    int __cdecl prefix##suffix(const unit *path, struct lr_stat##suffix *out) \
    { \
        struct lr_stat64 full; \
        if (!out) \
            return lr_file_invalid(22); \
        if (prefix##64(path, &full)) \
            return -1; \
        return lr_project##suffix(out, &full); \
    }

#endif
