// SPDX-License-Identifier: MIT
#ifndef LONGREACH_GNU_LCONV_H
#define LONGREACH_GNU_LCONV_H

/* Include after locale.h and all client feature macros. Define
   LR_P3_LCONV before the first Longreach header for P3 AMD64. */
#if !defined(__clang__) || !defined(__MINGW32__) || !defined(_WIN32)
#error Longreach locale contracts require Clang targeting Windows GNU
#endif
#include <longreach/lconv.h>

#ifdef __cplusplus
#define LR_LCONV_CHECK(test) static_assert(test, #test)
#define LR_LCONV_SAME(a, b) __is_same(a, b)
#else
#define LR_LCONV_CHECK(test) _Static_assert(test, #test)
#define LR_LCONV_SAME(a, b) __builtin_types_compatible_p(a, b)
#endif

#define LR_LCONV_FIELD(name) \
    LR_LCONV_CHECK(__builtin_offsetof(struct lconv, name) == __builtin_offsetof(struct lr_lconv, name)); \
    LR_LCONV_CHECK(LR_LCONV_SAME(__typeof__(((struct lconv *)0)->name), __typeof__(((struct lr_lconv *)0)->name)))

LR_LCONV_CHECK(sizeof(struct lconv) == sizeof(struct lr_lconv));
#ifdef LR_P3_LCONV
LR_LCONV_CHECK(sizeof(struct lconv) == 152);
LR_LCONV_FIELD(_W_decimal_point);
LR_LCONV_FIELD(_W_thousands_sep);
LR_LCONV_FIELD(_W_int_curr_symbol);
LR_LCONV_FIELD(_W_currency_symbol);
LR_LCONV_FIELD(_W_mon_decimal_point);
LR_LCONV_FIELD(_W_mon_thousands_sep);
LR_LCONV_FIELD(_W_positive_sign);
LR_LCONV_FIELD(_W_negative_sign);
#else
LR_LCONV_CHECK(sizeof(struct lconv) == (sizeof(void *) == 4 ? 48 : 88));
#endif
LR_LCONV_CHECK(__alignof__(struct lconv) == __alignof__(struct lr_lconv));
LR_LCONV_FIELD(decimal_point);
LR_LCONV_FIELD(thousands_sep);
LR_LCONV_FIELD(grouping);
LR_LCONV_FIELD(int_curr_symbol);
LR_LCONV_FIELD(currency_symbol);
LR_LCONV_FIELD(mon_decimal_point);
LR_LCONV_FIELD(mon_thousands_sep);
LR_LCONV_FIELD(mon_grouping);
LR_LCONV_FIELD(positive_sign);
LR_LCONV_FIELD(negative_sign);
LR_LCONV_FIELD(int_frac_digits);
LR_LCONV_FIELD(frac_digits);
LR_LCONV_FIELD(p_cs_precedes);
LR_LCONV_FIELD(p_sep_by_space);
LR_LCONV_FIELD(n_cs_precedes);
LR_LCONV_FIELD(n_sep_by_space);
LR_LCONV_FIELD(p_sign_posn);
LR_LCONV_FIELD(n_sign_posn);

#undef LR_LCONV_FIELD
#undef LR_LCONV_SAME
#undef LR_LCONV_CHECK
#endif
