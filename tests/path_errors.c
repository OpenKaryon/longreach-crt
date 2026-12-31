// SPDX-License-Identifier: MIT
/* Internal translation test. Exercise the Win32 result codes offline. */
#include "../src/file_private.h"

int path_errors(void)
{
    const unsigned long missing[] = {53, 67, 161};
    for (unsigned i = 0; i < sizeof(missing) / sizeof(*missing); ++i) {
        *_errno() = 0;
        if (lr_io_failure(missing[i]) != -1 || *_errno() != 2)
            return 60 + (int)i;
    }
    return 0;
}
