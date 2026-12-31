// SPDX-License-Identifier: MIT
#include "locale_private.h"

constinit unsigned lr_global_key = 0;

unsigned lr_thread_key(unsigned long index)
{
    if (index == LR_NO_SLOT)
        return 0;
    unsigned long saved = GetLastError();
    unsigned encoded = (unsigned)(lr_uintptr_t)TlsGetValue(index);
    SetLastError(saved);
    return encoded;
}

unsigned lr_current_key(void)
{
    unsigned encoded = lr_thread_key(__atomic_load_n(&lr_locale_slot, __ATOMIC_ACQUIRE));
    return encoded ? encoded - 1 : __atomic_load_n(&lr_global_key, __ATOMIC_ACQUIRE);
}
