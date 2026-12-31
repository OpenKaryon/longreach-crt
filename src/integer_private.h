// SPDX-License-Identifier: MIT
#ifndef LONGREACH_INTEGER_PRIVATE_H
#define LONGREACH_INTEGER_PRIVATE_H
#include <longreach/locale.h>

#ifdef __cplusplus
extern "C" {
#endif

enum lr_integer_kind { LR_I32, LR_U32, LR_I64, LR_U64 };

/* Negative results are returned modulo 2^64. The caller converts to the
   requested Windows width, including the 32-bit unsigned wrap case. */
unsigned long long lr_parse_bytes(const char *, char **, int, lr_locale_t, enum lr_integer_kind);
unsigned long long lr_parse_wide(const lr_wchar_t *, lr_wchar_t **, int, lr_locale_t,
                                 enum lr_integer_kind);

#ifdef __cplusplus
}
#endif
#endif
