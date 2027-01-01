// SPDX-License-Identifier: MIT
#ifndef LONGREACH_NUMBER_PRIVATE_H
#define LONGREACH_NUMBER_PRIVATE_H
#include <longreach/locale.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Two integer buffers, each large enough for a normalized operand.
   Up to 800 significant decimal digits for binary32/64, or 11600 for
   extended precision. At most 32 hex digits are needed in any format. */
enum { LR_SHORT_WORDS = 104, LR_LONG_WORDS = 1216 };
struct lr_number {
    unsigned long long significand;
    unsigned short sign_exponent;
};

enum lr_number_style { LR_STANDARD_NUMBER, LR_LEGACY_ATOF, LR_SCAN_NUMBER };

/* The leading bit is explicit even for the binary32 and binary64 paths. */
struct lr_number lr_parse_number(const void *src, int wide, lr_size_t *used,
                                 lr_locale_t locale, int precision, unsigned *workspace,
                                 enum lr_number_style style);

float lr_number_single(const void *src, int wide, lr_size_t *used, lr_locale_t locale);
double lr_number_double(const void *src, int wide, lr_size_t *used, lr_locale_t locale);
long double lr_number_long(const void *src, int wide, lr_size_t *used, lr_locale_t locale);

static inline double lr_double(struct lr_number n)
{
    const auto raw = ((unsigned long long)(n.sign_exponent >> 15) << 63) |
                 ((unsigned long long)(n.sign_exponent & 0x7fff) << 52) |
                 (n.significand & 0xfffffffffffffULL);
    return __builtin_bit_cast(double, raw);
}

#ifdef __cplusplus
}
#endif
#endif
