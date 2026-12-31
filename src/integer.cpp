// SPDX-License-Identifier: MIT
#include "integer_private.h"
#include "locale_private.h"
#include "parameter_private.h"

typedef unsigned long long magnitude;
static_assert(sizeof(long) == 4 && sizeof(magnitude) == 8, "Windows integer widths");

static unsigned unit(const void *src, lr_size_t index, int wide)
{
    return wide ? ((const lr_wchar_t *)src)[index] : ((const unsigned char *)src)[index];
}

static unsigned digit(unsigned ch)
{
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    if (ch >= 'A' && ch <= 'Z')
        return ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'z')
        return ch - 'a' + 10;
    return 36;
}

/* Scan in source units. An implicit call snapshots LC_CTYPE only once. */
static magnitude parse(const void *src, int wide, lr_size_t *used, unsigned base,
                       lr_locale_t locale, enum lr_integer_kind kind)
{
    *used = 0;
    if (!src || base == 1 || base > 36) {
        lr_bad_argument(22);
        return 0;
    }
    lr_locale snapshot = {locale ? locale->key : lr_current_key()};
    lr_size_t i = 0;
    unsigned ch = unit(src, i, wide);
    while (wide ? _iswspace_l((lr_wint_t)ch, &snapshot) :
                  _isctype_l((int)ch, LR_SPACE, &snapshot))
        ch = unit(src, ++i, wide);
    int negative = ch == '-';
    if (negative || ch == '+')
        ch = unit(src, ++i, wide);
    if ((base == 0 || base == 16) && ch == '0') {
        unsigned next = unit(src, i + 1, wide);
        if ((next == 'x' || next == 'X') && digit(unit(src, i + 2, wide)) < 16) {
            base = 16;
            i += 2;
        }
    }
    if (base == 0)
        base = ch == '0' ? 8 : 10;

    magnitude limit;
    switch (kind) {
    case LR_I32: limit = negative ? 0x80000000U : 0x7fffffffU; break;
    case LR_U32: limit = 0xffffffffU; break;
    case LR_I64: limit = (1ULL << 63) - !negative; break;
    case LR_U64: limit = ~0ULL; break;
    default: __builtin_unreachable();
    }
    lr_size_t first = i;
    magnitude value = 0;
    int overflow = 0;
    for (;; ++i) {
        unsigned d = digit(unit(src, i, wide));
        if (d >= base)
            break;
        if (overflow)
            continue;
        /* Two halves keep the i686 build free of 64-bit divide helpers. */
        magnitude low = (magnitude)(unsigned)value * base + d;
        magnitude high = (magnitude)(unsigned)(value >> 32) * base + (low >> 32);
        value = (high << 32) | (unsigned)low;
        overflow = (high >> 32) != 0 || value > limit;
    }
    if (i != first)
        *used = i;
    if (overflow) {
        *_errno() = 34;
        return limit;
    }
    return negative ? 0ULL - value : value;
}

magnitude lr_parse_bytes(const char *text, char **end, int base, lr_locale_t locale,
                         enum lr_integer_kind kind)
{
    lr_size_t used;
    magnitude value = parse(text, 0, &used, (unsigned)base, locale, kind);
    if (end)
        *end = text ? (char *)text + used : 0;
    return value;
}

magnitude lr_parse_wide(const lr_wchar_t *text, lr_wchar_t **end, int base, lr_locale_t locale,
                        enum lr_integer_kind kind)
{
    lr_size_t used;
    magnitude value = parse(text, 1, &used, (unsigned)base, locale, kind);
    if (end)
        *end = text ? (lr_wchar_t *)text + used : 0;
    return value;
}

extern "C" long long __cdecl _strtoi64_l(const char *text, char **end, int base, lr_locale_t locale)
{
    return (long long)lr_parse_bytes(text, end, base, locale, LR_I64);
}

extern "C" unsigned long long __cdecl _strtoui64_l(const char *text, char **end, int base, lr_locale_t locale)
{
    return lr_parse_bytes(text, end, base, locale, LR_U64);
}
