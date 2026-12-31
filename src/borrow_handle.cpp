// SPDX-License-Identifier: MIT
#include "file_private.h"

extern "C" __declspec(dllimport) __INTPTR_TYPE__ __cdecl _get_osfhandle(int);

void *lr_borrow_handle(int fd)
{
    __INTPTR_TYPE__ raw = fd < 0 ? -1 : _get_osfhandle(fd);
    if (raw == -1 || raw == -2 || !raw) {
        lr_file_invalid(9);
        return 0;
    }
    return (void *)raw;
}
