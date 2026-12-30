// SPDX-License-Identifier: MIT
#include "scan_private.h"
#include "integer_private.h"
#include "encoding_private.h"
#include "number_private.h"
#include "parameter_private.h"

__declspec(dllimport) void *__cdecl malloc(lr_size_t);
__declspec(dllimport) void __cdecl free(void *);

enum length { BYTE, SHORT, NORMAL, LONG, LONG_LONG, POINTER_SIZE, EXTENDED };

struct input {
    const void *data;
    int wide;
};

static unsigned unit(struct input s, lr_size_t i)
{
    return s.wide ? ((const lr_wchar_t *)s.data)[i] : ((const unsigned char *)s.data)[i];
}

static int space(unsigned ch, int wide, lr_locale_t locale)
{
    return wide ? _iswspace_l((lr_wint_t)ch, locale) : _isctype_l((int)ch, LR_SPACE, locale);
}

static enum length length_of(struct input fmt, lr_size_t *index)
{
    lr_size_t p = *index;
    enum length kind = NORMAL;
    unsigned ch = unit(fmt, p);
    if (ch == 'h' || ch == 'l') {
        int twice = unit(fmt, ++p) == ch;
        p += twice;
        kind = ch == 'h' ? (twice ? BYTE : SHORT) : (twice ? LONG_LONG : LONG);
    } else if (ch == 'L' || ch == 'j' || ch == 'z' || ch == 't' || ch == 'w') {
        ++p;
        if (ch == 'L' || ch == 'w')
            kind = ch == 'L' ? EXTENDED : LONG;
        else
            kind = ch == 'j' ? LONG_LONG : POINTER_SIZE;
    } else if (ch == 'I') {
        ++p;
        if (unit(fmt, p) == '6' && unit(fmt, p + 1) == '4') {
            p += 2;
            kind = LONG_LONG;
        } else if (unit(fmt, p) == '3' && unit(fmt, p + 1) == '2') {
            p += 2;
        } else {
            kind = POINTER_SIZE;
        }
    }
    *index = p;
    return kind;
}

#include "scan_char.inc"

static unsigned long long read_integer(const void *src, int wide, int base, lr_locale_t locale,
                                       enum lr_integer_kind kind, lr_size_t *used)
{
    if (wide) {
        lr_wchar_t *stop;
        unsigned long long value = lr_parse_wide(src, &stop, base, locale, kind);
        *used = stop - (const lr_wchar_t *)src;
        return value;
    }
    char *stop;
    unsigned long long value = lr_parse_bytes(src, &stop, base, locale, kind);
    *used = stop - (const char *)src;
    return value;
}

/* Retrieve the exact pointer type at the call site for each ABI. */
#define LR_STORE(type, value) (*__builtin_va_arg(args, type *) = (type)(value))
#define LR_INTEGER(prefix, value) do { \
    switch (kind) { \
    case BYTE: LR_STORE(prefix char, value); break; \
    case SHORT: LR_STORE(prefix short, value); break; \
    case LONG: LR_STORE(prefix long, value); break; \
    case LONG_LONG: LR_STORE(prefix long long, value); break; \
    case POINTER_SIZE: \
        if (sizeof(void *) == 8) { LR_STORE(prefix long long, value); } \
        else { LR_STORE(prefix int, value); } \
        break; \
    default: LR_STORE(prefix int, value); break; \
    } \
} while (0)

#ifdef LR_ISO_WIDE_SCAN
int __cdecl __mingw_vswscanf(const lr_wchar_t *src, const lr_wchar_t *pattern,
                             __builtin_va_list source)
{
    const int wide = 1, default_wide = 0;
    lr_locale_t locale = 0;
#else
int lr_vscan(const void *src, const void *pattern, int wide, lr_locale_t locale,
             __builtin_va_list source)
{
    const int default_wide = wide;
#endif
    if (!src || !pattern) {
        lr_bad_argument(22);
        return -1;
    }
    struct lr_locale snapshot = {locale ? locale->key : lr_current_key()};
    locale = &snapshot;
    struct input text = {src, wide}, fmt = {pattern, wide};
    __builtin_va_list args;
    __builtin_va_copy(args, source);
    lr_size_t p = 0, f = 0;
    int assigned = 0, converted = 0, exhausted = 0;
    while (unit(fmt, f)) {
        if (space(unit(fmt, f), wide, locale)) {
            do {
                ++f;
            } while (space(unit(fmt, f), wide, locale));
            while (space(unit(text, p), wide, locale))
                ++p;
            continue;
        }
        if (unit(fmt, f) != '%' || unit(fmt, f + 1) == '%') {
            f += unit(fmt, f) == '%';
            if (!unit(text, p) || unit(text, p) != unit(fmt, f)) {
                exhausted = !unit(text, p);
                break;
            }
            ++p;
            ++f;
            continue;
        }
        ++f;
        int skip = unit(fmt, f) == '*';
        f += skip;
        lr_size_t width = 0;
        while (unit(fmt, f) >= '0' && unit(fmt, f) <= '9') {
            unsigned d = unit(fmt, f++) - '0';
            if (width > ((lr_size_t)-1 - d) / 10)
                goto done;
            width = width * 10 + d;
        }
        enum length kind = length_of(fmt, &f);
        unsigned code = unit(fmt, f++);
        if (!code)
            break;
        if (code == 'n') {
            if (!skip)
                LR_INTEGER(signed, p);
            converted = 1;
            continue;
        }
        int opposite = code == 'C' || code == 'S';
        if (opposite)
            code |= 32;
        if (code != 'c' && code != '[')
            while (space(unit(text, p), wide, locale))
                ++p;
        if (!unit(text, p)) {
            exhausted = 1;
            break;
        }

        if (code == 's' || code == 'c' || code == '[') {
            if (kind != NORMAL && kind != SHORT && kind != LONG)
                break;
            int to_wide = kind == NORMAL ? default_wide != opposite : kind == LONG;
            lr_size_t set = f, limit = f;
            if (code == '[') {
#ifndef LR_ISO_WIDE_SCAN
                if (to_wide != wide)
                    break;
#endif
                limit += unit(fmt, limit) == '^';
                limit += unit(fmt, limit) == ']';
                while (unit(fmt, limit) && unit(fmt, limit) != ']')
                    ++limit;
                if (!unit(fmt, limit))
                    break;
                f = limit + 1;
            }
            if (!width)
                width = code == 'c' ? 1 : (lr_size_t)-1;
            void *out = 0;
            if (!skip) {
                if (to_wide)
                    out = __builtin_va_arg(args, lr_wchar_t *);
                else
                    out = __builtin_va_arg(args, char *);
            }
            lr_size_t n = characters(text, p, fmt, set, limit, code, width, to_wide, out, locale);
            if (!n)
                break;
            p += n;
        } else {
            unsigned lower = code | 32;
            int real = lower == 'f' || lower == 'e' || lower == 'g' || lower == 'a';
            int integer = code == 'i' || code == 'd' || code == 'u' ||
                          lower == 'x' || code == 'o' || code == 'p';
            if (!real && !integer)
                break;

            /* Terminate a bounded field before delegating to the parsers. */
            union { char bytes[96]; lr_wchar_t units[96]; } buffer;
            void *heap = 0;
            const void *input = wide ? (const void *)((const lr_wchar_t *)src + p) :
                                       (const char *)src + p;
            if (width) {
                lr_size_t n = 0;
                while (n < width && unit(text, p + n))
                    ++n;
                if (n == width) {
                    lr_size_t size = wide ? sizeof(lr_wchar_t) : 1;
                    if (n >= sizeof(buffer.bytes)) {
                        if (n >= (lr_size_t)-1 / size || !(heap = malloc((n + 1) * size))) {
                            exhausted = 1;
                            break;
                        }
                    }
                    if (wide) {
                        lr_wchar_t *copy = heap ? heap : buffer.units;
                        for (lr_size_t i = 0; i < n; ++i)
                            copy[i] = ((const lr_wchar_t *)input)[i];
                        copy[n] = 0;
                        input = copy;
                    } else {
                        char *copy = heap ? heap : buffer.bytes;
                        for (lr_size_t i = 0; i < n; ++i)
                            copy[i] = ((const char *)input)[i];
                        copy[n] = 0;
                        input = copy;
                    }
                }
            }
            lr_size_t used;
            if (real) {
                if (kind == EXTENDED) {
                    long double value = lr_number_long(input, wide, &used, locale);
                    if (used && !skip)
                        LR_STORE(long double, value);
                } else if (kind == LONG) {
                    double value = lr_number_double(input, wide, &used, locale);
                    if (used && !skip)
                        LR_STORE(double, value);
                } else {
                    float value = lr_number_single(input, wide, &used, locale);
                    if (used && !skip)
                        LR_STORE(float, value);
                }
            } else {
                int sign = code == 'd' || code == 'i';
                int base = code == 'i' ? 0 : code == 'o' ? 8 : lower == 'x' || code == 'p' ? 16 : 10;
                int large = kind == LONG_LONG ||
                            ((kind == POINTER_SIZE || code == 'p') && sizeof(void *) == 8);
                enum lr_integer_kind type = sign ? (large ? LR_I64 : LR_I32) :
                                                  (large ? LR_U64 : LR_U32);
                unsigned long long value = read_integer(input, wide, base, locale, type, &used);
                if (used && !skip) {
                    if (code == 'p')
                        *__builtin_va_arg(args, void **) = (void *)(lr_uintptr_t)value;
                    else if (sign)
                        LR_INTEGER(signed, value);
                    else
                        LR_INTEGER(unsigned, value);
                }
            }
            if (heap)
                free(heap);
            if (!used)
                break;
            p += used;
        }
        converted = 1;
        assigned += !skip;
    }
done:
    __builtin_va_end(args);
    return exhausted && !converted ? -1 : assigned;
}
