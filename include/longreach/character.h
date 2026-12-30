// SPDX-License-Identifier: MIT
#ifndef LONGREACH_CHARACTER_H
#define LONGREACH_CHARACTER_H

#ifdef __cplusplus
extern "C" {
#endif

int __cdecl lr_mb_cur_max(void);
/* Snapshot indexed by EOF (-1) and unsigned byte. Never write through it. */
const unsigned short *__cdecl lr_ctype_table(void);

#ifdef __cplusplus
}
#endif

/* Opt in after including the native declarations. */
#if defined(LR_USE_CHARACTER_TABLE) || defined(LR_USE_MINGW_CHARACTER_DATA)
#undef MB_CUR_MAX
#define MB_CUR_MAX (lr_mb_cur_max())
#undef _pctype
#define _pctype (lr_ctype_table())
#endif

/* MinGW source expressions only. Never take the address or assign to it. */
#ifdef LR_USE_MINGW_CHARACTER_DATA
#undef __mb_cur_max
#define __mb_cur_max (lr_mb_cur_max())
#endif
#endif
