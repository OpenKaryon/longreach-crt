// SPDX-License-Identifier: MIT
#include "locale_private.h"
#include "number_private.h"

__declspec(dllimport) int *__cdecl _errno(void);

typedef unsigned long long bits;
struct format {
    int precision, bias, lowest, highest, keep;
    bits leading;
};

static const struct format single = {24, 127, -46, 38, 800, 1ULL << 23};
static const struct format standard = {53, 1023, -324, 308, 800, 1ULL << 52};
static const struct format extended = {64, 16383, -4951, 4932, 11600, 1ULL << 63};

struct digits {
    unsigned used;
    unsigned *word;
};

static void append(struct digits *v, unsigned multiplier, unsigned add)
{
    bits carry = add;
    for (unsigned i = 0; i < v->used; ++i) {
        bits x = (bits)v->word[i] * multiplier + carry;
        v->word[i] = (unsigned)x;
        carry = x >> 32;
    }
    if (carry)
        v->word[v->used++] = (unsigned)carry;
}

static int order(const struct digits *a, const struct digits *b)
{
    if (a->used != b->used)
        return a->used < b->used ? -1 : 1;
    for (unsigned i = a->used; i; --i) {
        unsigned x = a->word[i - 1], y = b->word[i - 1];
        if (x != y)
            return x < y ? -1 : 1;
    }
    return 0;
}

static void subtract(struct digits *a, const struct digits *b)
{
    bits borrow = 0;
    for (unsigned i = 0; i < a->used; ++i) {
        bits x = (bits)a->word[i] - (i < b->used ? b->word[i] : 0) - borrow;
        a->word[i] = (unsigned)x;
        borrow = x >> 63;
    }
    while (a->used && !a->word[a->used - 1])
        --a->used;
}

static struct lr_number infinity(const struct format *f)
{
    return (struct lr_number){f->leading, (unsigned short)(2 * f->bias + 1)};
}

static struct lr_number range_error(struct lr_number n)
{
    *_errno() = 34;
    return n;
}

static void powers_of_five(struct digits *v, long long count)
{
    while (count >= 13) {
        append(v, 1220703125, 0);
        count -= 13;
    }
    while (count-- > 0)
        append(v, 5, 0);
}

/* Scale the smaller integer close to the larger one before the final
   single-bit shifts. Each full word of difference permits 31 shifts. */
static struct lr_number rounded(struct digits *num, struct digits *den, const struct format *f,
                                int decimal, long long scale, int count, int tail)
{
    struct lr_number zero = {0, 0};
    den->used = 1;
    den->word[0] = 1;
    if (decimal) {
        long long exponent = scale + count - 1;
        if (exponent > f->highest)
            return range_error(infinity(f));
        if (exponent < f->lowest)
            return range_error(zero);
        if (scale > 0)
            powers_of_five(num, scale);
        else
            powers_of_five(den, -scale);
    }
    while (num->used > den->used + 1) {
        append(den, 1u << 31, 0);
        scale += 31;
    }
    while (den->used > num->used + 1) {
        append(num, 1u << 31, 0);
        scale -= 31;
    }
    while (order(num, den) >= 0) {
        append(den, 2, 0);
        ++scale;
    }
    while (order(num, den) < 0) {
        append(num, 2, 0);
        --scale;
    }
    if (scale > f->bias)
        return range_error(infinity(f));
    int half_min = 1 - f->bias - f->precision;
    if (scale < half_min)
        return range_error(zero);

    int tiny = scale < 1 - f->bias;
    int width = tiny ? (int)scale - half_min : f->precision;
    bits sig = 0;
    for (int i = 0; i < width; ++i) {
        sig <<= 1;
        if (order(num, den) >= 0) {
            subtract(num, den);
            ++sig;
        }
        append(num, 2, 0);
    }
    int half = order(num, den);
    if (half > 0 || (half == 0 && (tail || (sig & 1))))
        ++sig;
    if (tiny) {
        struct lr_number n = {sig, (unsigned short)(sig == f->leading)};
        return num->used || tail ? range_error(n) : n;
    }
    /* A carry wraps to zero for a full-width 64-bit significand. */
    if (sig == (f->leading << 1)) {
        sig = f->leading;
        if (++scale > f->bias)
            return range_error(infinity(f));
    }
    return (struct lr_number){sig, (unsigned short)(scale + f->bias)};
}

static unsigned unit(const void *text, int wide, lr_size_t i)
{
    return wide ? ((const lr_wchar_t *)text)[i] : ((const unsigned char *)text)[i];
}

static unsigned digit(unsigned ch)
{
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    ch |= 32;
    return ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : 16;
}

static int matches(const void *text, int wide, lr_size_t i, const char *lower)
{
    while (*lower)
        if ((unit(text, wide, i++) | 32) != (unsigned char)*lower++)
            return 0;
    return 1;
}

struct lr_number lr_parse_number(const void *text, int wide, lr_size_t *used,
                                 lr_locale_t locale, int precision, unsigned *workspace,
                                 enum lr_number_style style)
{
    const struct format *f = precision == 64 ? &extended : precision == 24 ? &single : &standard;
    struct lr_number result = {0, 0};
    *used = 0;
    if (!text) {
        *_errno() = 22;
        return result;
    }
    struct lr_locale snapshot;
    if (!locale) {
        snapshot.key = lr_current_key();
        locale = &snapshot;
    }
#define READ(i) unit(text, wide, (i))
    lr_size_t p = 0;
    while (wide ? _iswspace_l((lr_wint_t)READ(p), locale) : _isctype_l((int)READ(p), LR_SPACE, locale))
        ++p;
    unsigned sign = READ(p) == '-' ? 0x8000 : 0;
    if (sign || READ(p) == '+')
        ++p;
    int legacy = style == LR_LEGACY_ATOF;
    if (!legacy && matches(text, wide, p, "inf")) {
        *used = p + (matches(text, wide, p + 3, "inity") ? 8 : 3);
        result = infinity(f);
        result.sign_exponent |= sign;
        return result;
    }
    if (!legacy && matches(text, wide, p, "nan")) {
        p += 3;
        if (READ(p) == '(') {
            lr_size_t q = p + 1;
            while (digit(READ(q)) < 10 || ((READ(q) | 32) >= 'a' && (READ(q) | 32) <= 'z') ||
                   READ(q) == '_')
                ++q;
            if (READ(q) == ')')
                p = q + 1;
        }
        *used = p;
        result = infinity(f);
        result.significand |= f->leading >> 1;
        result.sign_exponent |= sign;
        return result;
    }

    unsigned radix = lr_category(locale, LR_LC_NUMERIC)->lcid == 0x0419 ? ',' : '.';
    int hex = !legacy && READ(p) == '0' && (READ(p + 1) | 32) == 'x' &&
              (digit(READ(p + 2)) < 16 || (READ(p + 2) == radix && digit(READ(p + 3)) < 16));
    if (hex)
        p += 2;
    unsigned base = hex ? 16 : 10;
    struct digits num = {0, workspace};
    struct digits den = {0, workspace + (precision == 64 ? LR_LONG_WORDS : LR_SHORT_WORDS)};
    int seen = 0, point = 0, kept = 0, tail = 0;
    long long scale = 0;
    for (;;) {
        if (!point && READ(p) == radix) {
            point = 1;
            ++p;
            continue;
        }
        unsigned d = digit(READ(p));
        if (d >= base)
            break;
        ++p;
        seen = 1;
        scale -= point;
        if (!kept && !d)
            continue;
        if (kept < (hex ? 32 : f->keep)) {
            append(&num, base, d);
            ++kept;
        } else {
            ++scale;
            tail |= d != 0;
        }
    }
    if (!seen)
        return result;
    if (hex)
        scale *= 4;
    unsigned marker = READ(p) | 32;
    if (marker == (unsigned)(hex ? 'p' : 'e') || (legacy && marker == 'd')) {
        lr_size_t q = p + 1;
        int minus = READ(q) == '-';
        if (minus || READ(q) == '+')
            ++q;
        if (digit(READ(q)) < 10) {
            long long exponent = 0;
            while (digit(READ(q)) < 10) {
                if (exponent < 100000000000LL)
                    exponent = exponent * 10 + digit(READ(q));
                ++q;
            }
            scale += minus ? -exponent : exponent;
            p = q;
        }
    }
#undef READ
    *used = p;
    if (kept)
        result = rounded(&num, &den, f, !hex, scale, kept, tail);
    result.sign_exponent |= sign;
    return result;
}

double __cdecl _strtod_l(const char *text, char **end, lr_locale_t locale)
{
    unsigned work[2 * LR_SHORT_WORDS];
    lr_size_t used;
    struct lr_number n = lr_parse_number(text, 0, &used, locale, 53, work, LR_STANDARD_NUMBER);
    if (end)
        *end = text ? (char *)text + used : 0;
    return lr_double(n);
}
