// SPDX-License-Identifier: MIT
/* Extend the documented native AMD64 lconv prefix without replacing
   the system's implicit locale or its formatting implementation. */
#include "owner.hpp"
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
static_assert(sizeof(struct native_lconv) == 88, "native AMD64 lconv prefix");
static_assert(sizeof(struct lr_lconv) == 152, "MinGW 13 AMD64 lconv");
static_assert(__builtin_offsetof(struct lr_lconv, _W_decimal_point) == 88, "wide field boundary");

extern "C" __declspec(dllimport) struct native_lconv *__cdecl lr_os_localeconv(void);
extern "C" __declspec(dllimport) char *__cdecl lr_os_setlocale(int, const char *);
extern "C" __declspec(dllimport) int *__cdecl _errno(void);
extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);
extern "C" __declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned, unsigned long,
    const char *, int, lr_wchar_t *, int);

extern "C" __declspec(dllimport) unsigned __stdcall GetACP(void);
extern "C" __declspec(dllimport) int __stdcall IsValidCodePage(unsigned);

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

// Set errno at the ABI boundary, after local cleanup has completed.
static int build_view(lr_lconv *&published)
{
    unsigned numeric, monetary;
    if (!codepage(LR_LC_NUMERIC, &numeric) || !codepage(LR_LC_MONETARY, &monetary))
        return 22;
    const struct native_lconv *native = lr_os_localeconv();
    if (!native)
        return 22;
    const char *fields[10] = {native->decimal_point, native->thousands_sep, native->grouping,
        native->int_curr_symbol, native->currency_symbol, native->mon_decimal_point,
        native->mon_thousands_sep, native->mon_grouping, native->positive_sign, native->negative_sign};
    lr_size_t lengths[10], total = sizeof(struct lr_lconv);
    for (unsigned i = 0; i < 10; ++i) {
        if (!fields[i])
            return 22;
        lr_size_t n = 0;
        while (fields[i][n])
            ++n;
        lengths[i] = n + 1;
        if (!lengths[i] || __builtin_add_overflow(total, lengths[i], &total))
            return 34;
    }
    if (total & 1) {
        if (__builtin_add_overflow(total, (lr_size_t)1, &total))
            return 34;
    }
    static constexpr unsigned index[8] = {0, 1, 3, 4, 5, 6, 8, 9};
    int widths[8];
    for (unsigned i = 0; i < 8; ++i) {
        widths[i] = MultiByteToWideChar(i < 2 ? numeric : monetary, 8, fields[index[i]], -1, 0, 0);
        lr_size_t bytes = (lr_size_t)widths[i] * sizeof(lr_wchar_t);
        if (!widths[i])
            return 42;
        if (__builtin_add_overflow(total, bytes, &total))
            return 34;
    }
    // Keep offsets relative to the whole allocation. The header alone
    // does not span the narrow and aligned wide strings that follow it.
    Owner<unsigned char, free> pending(static_cast<unsigned char *>(malloc(total)));
    auto *storage = pending.get();
    if (!storage)
        return 12;
    auto *result = reinterpret_cast<lr_lconv *>(storage);
    __builtin_memcpy(result, native, sizeof(*native));
    char **dest[10] = {&result->decimal_point, &result->thousands_sep, &result->grouping,
        &result->int_curr_symbol, &result->currency_symbol, &result->mon_decimal_point,
        &result->mon_thousands_sep, &result->mon_grouping, &result->positive_sign, &result->negative_sign};
    lr_size_t offset = sizeof(*result);
    for (unsigned i = 0; i < 10; ++i) {
        *dest[i] = static_cast<char *>(__builtin_memcpy(storage + offset, fields[i], lengths[i]));
        offset += lengths[i];
    }
    static_assert(alignof(lr_wchar_t) == 2);
    offset += offset & 1;
    lr_wchar_t **wide[8] = {&result->_W_decimal_point, &result->_W_thousands_sep,
        &result->_W_int_curr_symbol, &result->_W_currency_symbol, &result->_W_mon_decimal_point,
        &result->_W_mon_thousands_sep, &result->_W_positive_sign, &result->_W_negative_sign};
    for (unsigned i = 0; i < 8; ++i) {
        *wide[i] = reinterpret_cast<lr_wchar_t *>(storage + offset);
        if (MultiByteToWideChar(i < 2 ? numeric : monetary, 8, *dest[index[i]], -1,
                              *wide[i], widths[i]) != widths[i])
            return 42;
        offset += (lr_size_t)widths[i] * sizeof(lr_wchar_t);
    }
    void **slot = lr_native_locale_storage();
    if (!slot)
        return 12;
    void *previous = *slot;
    *slot = pending.release();
    free(previous);
    published = result;
    return 0;
}

extern "C" lr_lconv *__cdecl localeconv(void)
{
    lr_lconv *view = nullptr;
    if (int error = build_view(view))
        *_errno() = error;
    return view;
}

LR_BIND(localeconv);
