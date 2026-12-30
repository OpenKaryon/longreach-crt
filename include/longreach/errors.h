// SPDX-License-Identifier: MIT
#ifndef LONGREACH_ERRORS_H
#define LONGREACH_ERRORS_H

#ifdef __cplusplus
extern "C" {
#endif
#ifdef LR_ERROR_INDIRECT
#define LR_ERROR_API __declspec(dllimport)
#else
#define LR_ERROR_API
#endif

LR_ERROR_API int __cdecl _get_errno(int *value);
LR_ERROR_API int __cdecl _set_errno(int value);
LR_ERROR_API int __cdecl _get_doserrno(unsigned long *value);
LR_ERROR_API int __cdecl _set_doserrno(unsigned long value);

#undef LR_ERROR_API
#ifdef __cplusplus
}
#endif
#endif
