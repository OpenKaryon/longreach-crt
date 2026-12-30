// SPDX-License-Identifier: MIT
#ifndef LONGREACH_TYPES_H
#define LONGREACH_TYPES_H

typedef __SIZE_TYPE__ lr_size_t;
typedef __UINTPTR_TYPE__ lr_uintptr_t;
#ifdef __cplusplus
typedef wchar_t lr_wchar_t;
#else
typedef __WCHAR_TYPE__ lr_wchar_t;
#endif

#endif
