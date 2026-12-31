// SPDX-License-Identifier: MIT
#include <longreach/file_contract.h>
#include <longreach/stat.h>

#if !defined(__i386__) || LR_FILE_TIME_BITS != 32 || LR_FILE_OFFSET_BITS != 64
#error The old direct _stat spelling belongs to the i686 H5 profile
#endif

/* MinGW callers can request this 36-byte interface by direct call.
   The separate __imp___stat pointer already targets _stat32. */
extern "C" int __cdecl _stat(const char *path, lr_stat32 *status)
{
    return _stat32(path, status);
}
