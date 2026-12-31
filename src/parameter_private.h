// SPDX-License-Identifier: MIT
#ifndef LONGREACH_PARAMETER_PRIVATE_H
#define LONGREACH_PARAMETER_PRIVATE_H
#include <longreach/base.h>

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllimport) int *__cdecl _errno(void);

static inline int lr_bad_argument(int code)
{
    _invalid_parameter_handler handler = _get_invalid_parameter_handler();
    if (handler)
        handler(0, 0, 0, 0, 0);
    *_errno() = code;
    return code;
}

#ifdef __cplusplus
}
#endif
#endif
