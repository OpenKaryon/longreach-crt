// SPDX-License-Identifier: MIT
#include <longreach/time.h>
#include "parameter_private.h"

extern "C" double __cdecl _difftime64(lr_time64_t end, lr_time64_t start)
{
    if (end < 0 || start < 0) {
        lr_bad_argument(22);
        return 0.0;
    }
    /* The Unix epoch is valid in the system difftime and GNU callers.
       Two nonnegative signed times have a representable signed difference.
       Preserve single seconds by subtracting before conversion. */
    return (double)(end - start);
}

extern "C" double __cdecl _difftime32(lr_time32_t end, lr_time32_t start)
{
    return _difftime64(end, start);
}
