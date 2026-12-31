// SPDX-License-Identifier: MIT
#ifndef LONGREACH_PATH_VARIANT_H
#define LONGREACH_PATH_VARIANT_H
#include "file_private.h"

/* Convert only after the full-width query has succeeded. */
template<auto query, auto project, class Input, class Record>
static int lr_status_as(Input input, Record *out)
{
    if (!out)
        return lr_file_invalid(22);
    lr_stat64 full;
    if (query(input, &full))
        return -1;
    return project(out, &full);
}

#endif
