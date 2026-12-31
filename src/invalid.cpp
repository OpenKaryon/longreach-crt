// SPDX-License-Identifier: MIT
#include <longreach/base.h>

/* One owner per linked image. This does not install a handler inside the OS. */
static constinit _invalid_parameter_handler handler = nullptr;

extern "C" _invalid_parameter_handler __cdecl _set_invalid_parameter_handler(_invalid_parameter_handler next)
{
    return __atomic_exchange_n(&handler, next, __ATOMIC_ACQ_REL);
}

extern "C" _invalid_parameter_handler __cdecl _get_invalid_parameter_handler(void)
{
    return __atomic_load_n(&handler, __ATOMIC_ACQUIRE);
}
