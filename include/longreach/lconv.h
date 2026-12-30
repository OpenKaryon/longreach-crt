// SPDX-License-Identifier: MIT
#ifndef LONGREACH_LCONV_H
#define LONGREACH_LCONV_H

#include <longreach/types.h>

/* Borrowed values are read-only. P3 AMD64 extends the legacy prefix. */
struct lr_lconv {
    char *decimal_point, *thousands_sep, *grouping;
    char *int_curr_symbol, *currency_symbol, *mon_decimal_point;
    char *mon_thousands_sep, *mon_grouping, *positive_sign, *negative_sign;
    char int_frac_digits, frac_digits;
    char p_cs_precedes, p_sep_by_space, n_cs_precedes, n_sep_by_space;
    char p_sign_posn, n_sign_posn;
#ifdef LR_P3_LCONV
#if !defined(__MINGW32__) || !defined(__x86_64__)
#error The P3 wide formatting fields require GNU AMD64
#endif
    lr_wchar_t *_W_decimal_point, *_W_thousands_sep;
    lr_wchar_t *_W_int_curr_symbol, *_W_currency_symbol;
    lr_wchar_t *_W_mon_decimal_point, *_W_mon_thousands_sep;
    lr_wchar_t *_W_positive_sign, *_W_negative_sign;
#endif
};

/* The locale layout can change without a change of time_t or off_t. */
#if defined(__clang__) && defined(__MINGW32__)
#ifdef __cplusplus
#define LR_PRIVATE_LCONV_ASSERT static_assert
#else
#define LR_PRIVATE_LCONV_ASSERT _Static_assert
#endif
#define LR_PRIVATE_LCONV_RECORD(n) \
    LR_PRIVATE_LCONV_ASSERT(sizeof(struct lr_lconv) == n, "GNU locale ABI"); \
    __asm__(".pushsection .drectve,\"yn\"\n" \
            ".ascii \" /FAILIFMISMATCH:LongreachLconvABI=" #n "\"\n" \
            ".popsection")
#ifdef LR_P3_LCONV
LR_PRIVATE_LCONV_RECORD(152);
#elif defined(__x86_64__)
LR_PRIVATE_LCONV_RECORD(88);
#elif defined(__i386__)
LR_PRIVATE_LCONV_RECORD(48);
#else
#error Unsupported Longreach GNU locale ABI
#endif
#undef LR_PRIVATE_LCONV_RECORD
#undef LR_PRIVATE_LCONV_ASSERT
#endif

#endif
