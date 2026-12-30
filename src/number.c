// SPDX-License-Identifier: MIT
#include "number_private.h"

float lr_number_single(const void *src, int wide, lr_size_t *used, lr_locale_t locale)
{
    unsigned work[2 * LR_SHORT_WORDS];
    struct lr_number n = lr_parse_number(src, wide, used, locale, 24, work, LR_STANDARD_NUMBER);
    union { unsigned raw; float value; } result;
    result.raw = ((unsigned)(n.sign_exponent >> 15) << 31) |
                 ((unsigned)(n.sign_exponent & 0x7fff) << 23) |
                 ((unsigned)n.significand & 0x7fffff);
    return result.value;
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
    union { struct lr_number raw; long double value; } result;
    _Static_assert(__builtin_offsetof(struct lr_number, sign_exponent) == 8, "extended layout");
    _Static_assert(__LDBL_MAX_EXP__ == 16384, "extended exponent");
    result.raw = lr_parse_number(src, wide, used, locale, 64, work, LR_STANDARD_NUMBER);
    return result.value;
#else
    _Static_assert(__LDBL_MANT_DIG__ == 53 && sizeof(long double) == 8, "double ABI");
    return lr_number_double(src, wide, used, locale);
#endif
}
