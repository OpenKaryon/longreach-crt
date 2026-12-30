// SPDX-License-Identifier: MIT
#ifndef LONGREACH_BASE_H
#define LONGREACH_BASE_H

#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (__cdecl *_invalid_parameter_handler)(
    const lr_wchar_t *, const lr_wchar_t *, const lr_wchar_t *, unsigned, lr_uintptr_t);

#ifdef LR_PARAMETER_INDIRECT
__declspec(dllimport)
#endif
_invalid_parameter_handler __cdecl _set_invalid_parameter_handler(_invalid_parameter_handler);
_invalid_parameter_handler __cdecl _get_invalid_parameter_handler(void);

/* Freestanding console profile. */
int __cdecl lr_main(void);
/* Callback supplied by the DLL owner. */
int __stdcall lr_dll_main(void *module, unsigned long reason, void *reserved);

#ifdef __cplusplus
}
#endif
#endif
