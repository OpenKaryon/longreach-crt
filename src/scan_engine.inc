// SPDX-License-Identifier: MIT
#include "scan_private.h"
#include "owner.hpp"
#include "integer_private.h"
#include "encoding_private.h"
#include "number_private.h"
#include "parameter_private.h"

extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);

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
        unsigned long long value = lr_parse_wide(static_cast<const lr_wchar_t *>(src), &stop, base, locale, kind);
        *used = stop - (const lr_wchar_t *)src;
        return value;
    }
    char *stop;
    unsigned long long value = lr_parse_bytes(static_cast<const char *>(src), &stop, base, locale, kind);
    *used = stop - (const char *)src;
    return value;
}

// Keep the va_list cursor in the caller and retrieve the exact destination type.
template<class T>
static void store(__builtin_va_list& args, T value)
{
    *__builtin_va_arg(args, T *) = value;
}

template<bool Signed, class S, class U>
static void store_as(__builtin_va_list& args, unsigned long long value)
{
    if constexpr (Signed)
        store(args, static_cast<S>(value));
    else
        store(args, static_cast<U>(value));
}

template<bool Signed>
static void store_integer(__builtin_va_list& args, length kind, unsigned long long value)
{
    switch (kind) {
    case BYTE: return store_as<Signed, signed char, unsigned char>(args, value);
    case SHORT: return store_as<Signed, short, unsigned short>(args, value);
    case LONG: return store_as<Signed, long, unsigned long>(args, value);
    case POINTER_SIZE:
        if constexpr (sizeof(void *) == 4)
            return store_as<Signed, int, unsigned>(args, value);
        [[fallthrough]];
    case LONG_LONG: return store_as<Signed, long long, unsigned long long>(args, value);
    default: return store_as<Signed, int, unsigned>(args, value);
    }
}

template<class Unit>
static const Unit *terminated(Unit *dst, const void *input, lr_size_t n)
{
    const auto *text = static_cast<const Unit *>(input);
    for (lr_size_t i = 0; i < n; ++i)
        dst[i] = text[i];
    dst[n] = 0;
    return dst;
}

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
                store_integer<true>(args, kind, p);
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
                unsigned cp = to_wide == wide ? 0 : wide ? utf16_set : lr_ctype(locale)->cp;
                limit += unit(fmt, limit) == '^';
                limit += unit(fmt, limit) == ']';
                while (unit(fmt, limit) && unit(fmt, limit) != ']') {
                    unsigned decoded;
                    unsigned n = set_unit(fmt, limit, cp, &decoded);
                    if (!n)
                        goto done;
                    limit += n;
                }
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
            bool encoding_error = false;
            lr_size_t n = characters(text, p, fmt, set, limit, code, width, to_wide,
                                     out, locale, encoding_error);
            if (encoding_error) {
                *_errno() = 42; // EILSEQ, as in _mbtowc_l.
                exhausted = 1;
                break;
            }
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
            constexpr lr_size_t capacity = 96;
            union { char bytes[capacity]; lr_wchar_t units[capacity]; } buffer;
            const void *input = wide ? static_cast<const void *>(static_cast<const lr_wchar_t *>(src) + p)
                                     : static_cast<const char *>(src) + p;
            lr_size_t n = 0;
            while (n < width && unit(text, p + n))
                ++n;
            const bool bounded = width && n == width;
            const bool allocate = bounded && n >= capacity;
            const lr_size_t size = wide ? sizeof(lr_wchar_t) : 1;
            if (allocate && n >= (lr_size_t)-1 / size) {
                exhausted = 1;
                break;
            }
            Owner<void, free> heap(allocate ? malloc((n + 1) * size) : nullptr);
            if (allocate && !heap.get()) {
                exhausted = 1;
                break;
            }
            if (bounded && wide) {
                buffer.units[0] = 0;
                input = terminated(allocate ? static_cast<lr_wchar_t *>(heap.get()) : buffer.units, input, n);
            } else if (bounded) {
                buffer.bytes[0] = 0;
                input = terminated(allocate ? static_cast<char *>(heap.get()) : buffer.bytes, input, n);
            }
            lr_size_t used;
            if (real) {
                if (kind == EXTENDED) {
                    long double value = lr_number_long(input, wide, &used, locale);
                    if (used && !skip)
                        store(args, value);
                } else if (kind == LONG) {
                    double value = lr_number_double(input, wide, &used, locale);
                    if (used && !skip)
                        store(args, value);
                } else {
                    float value = lr_number_single(input, wide, &used, locale);
                    if (used && !skip)
                        store(args, value);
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
                        store_integer<true>(args, kind, value);
                    else
                        store_integer<false>(args, kind, value);
                }
            }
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
