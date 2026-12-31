// SPDX-License-Identifier: MIT
#include "number_private.h"

static_assert(sizeof(void *) * 8 == EXPECT_BITS);
static_assert(sizeof(long double) == EXPECT_LDBL);

float lr_number_single(const void *src, int wide, lr_size_t *used, lr_locale_t locale)
{
    unsigned work[2 * LR_SHORT_WORDS];
    lr_number n = lr_parse_number(src, wide, used, locale, 24, work, LR_STANDARD_NUMBER);
    const auto raw = ((unsigned)(n.sign_exponent >> 15) << 31) |
                 ((unsigned)(n.sign_exponent & 0x7fff) << 23) |
                 ((unsigned)n.significand & 0x7fffff);
    return __builtin_bit_cast(float, raw);
}

double lr_number_double(const void *src, int wide, lr_size_t *used, lr_locale_t locale)
{
    unsigned work[2 * LR_SHORT_WORDS];
    return lr_double(lr_parse_number(src, wide, used, locale, 53, work, LR_STANDARD_NUMBER));
}

long double lr_number_long(const void *src, int wide, lr_size_t *used, lr_locale_t locale)
{
#if __LDBL_MANT_DIG__ == 64
    unsigned work[2 * LR_LONG_WORDS];
    static_assert(__builtin_offsetof(struct lr_number, sign_exponent) == 8, "extended layout");
    static_assert(__LDBL_MAX_EXP__ == 16384, "extended exponent");
    // Only the ten x87 payload bytes are significant. Do not copy padding.
    const auto raw = lr_parse_number(src, wide, used, locale, 64, work, LR_STANDARD_NUMBER);
    long double result = 0;
    __builtin_memcpy(&result, &raw, 10);
    return result;
#else
    static_assert(__LDBL_MANT_DIG__ == 53 && sizeof(long double) == 8, "double ABI");
    return lr_number_double(src, wide, used, locale);
#endif
}
