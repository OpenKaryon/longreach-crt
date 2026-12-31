// SPDX-License-Identifier: MIT
/* Internal translation test. Exercise the Win32 result codes offline. */
#include "../src/file_private.h"
#include <longreach/errors.h>

int path_errors(void)
{
    const unsigned long missing[] = {53, 67, 161};
    for (unsigned i = 0; i < sizeof(missing) / sizeof(*missing); ++i) {
        *_errno() = 0;
        if (lr_io_failure(missing[i]) != -1 || *_errno() != 2)
            return 60 + (int)i;
    }
    struct lr_stat64 record;
    unsigned long dos = 0;
    if (_set_doserrno(999) || _wstat64(L"lr-missing.dat", &record) != -1 ||
        *_errno() != 2 || _get_doserrno(&dos) || dos != 2)
        return 101;
    if (_set_doserrno(999) || _stat64("lr-missing.dat", &record) != -1 ||
        *_errno() != 2 || _get_doserrno(&dos) || dos != 2)
        return 102;
    return 0;
}
