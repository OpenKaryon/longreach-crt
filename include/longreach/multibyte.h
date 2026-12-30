// SPDX-License-Identifier: MIT
#ifndef LONGREACH_MULTIBYTE_H
#define LONGREACH_MULTIBYTE_H
#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Stateless profiles only. The caller retains ownership of any state. */
struct lr_mbstate;
#ifdef LR_MULTIBYTE_INDIRECT
__declspec(dllimport)
#endif
int __cdecl wcrtomb_s(lr_size_t *written, char *out, lr_size_t capacity,
                      lr_wchar_t unit, struct lr_mbstate *state);

#ifdef __cplusplus
}
#endif
#endif
