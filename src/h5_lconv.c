// SPDX-License-Identifier: MIT
/* Extend the documented native AMD64 lconv prefix without replacing
   the system's implicit locale or its formatting implementation. */
#include <longreach/lconv.h>
#include "calendar_private.h"
#include <longreach/locale.h>
#include "import_private.h"

struct native_lconv {
    char *decimal_point, *thousands_sep, *grouping;
    char *int_curr_symbol, *currency_symbol, *mon_decimal_point;
    char *mon_thousands_sep, *mon_grouping, *positive_sign, *negative_sign;
    char int_frac_digits, frac_digits;
    char p_cs_precedes, p_sep_by_space, n_cs_precedes, n_sep_by_space;
    char p_sign_posn, n_sign_posn;
};
_Static_assert(sizeof(struct native_lconv) == 88, "native AMD64 lconv prefix");
_Static_assert(sizeof(struct lr_lconv) == 152, "MinGW 13 AMD64 lconv");
_Static_assert(__builtin_offsetof(struct lr_lconv, _W_decimal_point) == 88, "wide field boundary");

__declspec(dllimport) struct native_lconv *__cdecl lr_os_localeconv(void);
__declspec(dllimport) char *__cdecl lr_os_setlocale(int, const char *);
__declspec(dllimport) int *__cdecl _errno(void);
__declspec(dllimport) void *__cdecl malloc(lr_size_t);
__declspec(dllimport) void __cdecl free(void *);
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned, unsigned long,
    const char *, int, lr_wchar_t *, int);

__declspec(dllimport) unsigned __stdcall GetACP(void);
__declspec(dllimport) int __stdcall IsValidCodePage(unsigned);

static int codepage(int category, unsigned *out)
{
    const char *name = lr_os_setlocale(category, 0);
    if (!name)
        return 0;
    unsigned page;
    if (name[0] == 'C' && !name[1]) {
        /* Native C lconv values are ASCII; use the installed system ACP. */
        page = GetACP();
    } else {
        /* Consume only the canonical native category result. No language
           lookup, requested-name parsing or regional fallback is needed. */
        const char *suffix = 0;
        unsigned length = 0;
        while (length < 256 && name[length]) {
            if (name[length] == '.')
                suffix = name + length + 1;
            ++length;
        }
        if (length == 256 || !suffix || suffix == name + 1 || !*suffix)
            return 0;
        page = 0;
        for (const char *p = suffix; *p; ++p) {
            unsigned digit = (unsigned char)*p - (unsigned)'0';
            if (digit > 9 || __builtin_mul_overflow(page, 10U, &page) ||
                __builtin_add_overflow(page, digit, &page))
                return 0;
        }
    }
    if (!page || !IsValidCodePage(page))
        return 0;
    *out = page;
    return 1;
}

static struct lr_lconv *failure(int error)
{
    *_errno() = error;
    return 0;
}

struct lr_lconv *__cdecl localeconv(void)
{
    unsigned numeric, monetary;
    if (!codepage(LR_LC_NUMERIC, &numeric) || !codepage(LR_LC_MONETARY, &monetary))
        return failure(22);
    const struct native_lconv *native = lr_os_localeconv();
    if (!native)
        return failure(22);
    const char *fields[10] = {native->decimal_point, native->thousands_sep, native->grouping,
        native->int_curr_symbol, native->currency_symbol, native->mon_decimal_point,
        native->mon_thousands_sep, native->mon_grouping, native->positive_sign, native->negative_sign};
    lr_size_t lengths[10], total = sizeof(struct lr_lconv);
    for (unsigned i = 0; i < 10; ++i) {
        if (!fields[i])
            return failure(22);
        lr_size_t n = 0;
        while (fields[i][n])
            ++n;
        lengths[i] = n + 1;
        if (!lengths[i] || __builtin_add_overflow(total, lengths[i], &total))
            return failure(34);
    }
    if (total & 1) {
        if (__builtin_add_overflow(total, (lr_size_t)1, &total))
            return failure(34);
    }
    static const unsigned index[8] = {0, 1, 3, 4, 5, 6, 8, 9};
    int widths[8];
    for (unsigned i = 0; i < 8; ++i) {
        widths[i] = MultiByteToWideChar(i < 2 ? numeric : monetary, 8, fields[index[i]], -1, 0, 0);
        lr_size_t bytes = (lr_size_t)widths[i] * sizeof(lr_wchar_t);
        if (!widths[i])
            return failure(42);
        if (__builtin_add_overflow(total, bytes, &total))
            return failure(34);
    }
    struct lr_lconv *result = malloc(total);
    if (!result)
        return failure(12);
    __builtin_memcpy(result, native, sizeof(*native));
    char **dest[10] = {&result->decimal_point, &result->thousands_sep, &result->grouping,
        &result->int_curr_symbol, &result->currency_symbol, &result->mon_decimal_point,
        &result->mon_thousands_sep, &result->mon_grouping, &result->positive_sign, &result->negative_sign};
    char *next = (char *)(result + 1);
    for (unsigned i = 0; i < 10; ++i) {
        *dest[i] = next;
        __builtin_memcpy(next, fields[i], lengths[i]);
        next += lengths[i];
    }
    if ((__UINTPTR_TYPE__)next & 1)
        ++next;
    lr_wchar_t **wide[8] = {&result->_W_decimal_point, &result->_W_thousands_sep,
        &result->_W_int_curr_symbol, &result->_W_currency_symbol, &result->_W_mon_decimal_point,
        &result->_W_mon_thousands_sep, &result->_W_positive_sign, &result->_W_negative_sign};
    for (unsigned i = 0; i < 8; ++i) {
        *wide[i] = (lr_wchar_t *)next;
        if (MultiByteToWideChar(i < 2 ? numeric : monetary, 8, *dest[index[i]], -1,
                              *wide[i], widths[i]) != widths[i]) {
            free(result);
            return failure(42);
        }
        next += (lr_size_t)widths[i] * sizeof(lr_wchar_t);
    }
    void **slot = lr_native_locale_storage();
    if (!slot) {
        free(result);
        return failure(12);
    }
    void *previous = *slot;
    *slot = result;
    free(previous);
    return result;
}

LR_BIND(localeconv);
