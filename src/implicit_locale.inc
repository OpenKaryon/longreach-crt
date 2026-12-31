// SPDX-License-Identifier: MIT
#include "parameter_private.h"
#include "date_private.h"

extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);

static int append_label(char **dest, char *end, const char *text)
{
    while (*text) {
        if (*dest == end)
            return 0;
        *(*dest)++ = *text++;
    }
    return 1;
}

static int compose(struct lr_label *item)
{
    char *p = item->name, *end = p + sizeof(item->name) - 1;
    for (int c = LR_LC_COLLATE; c <= LR_LC_TIME; ++c) {
        if ((c != LR_LC_COLLATE && !append_label(&p, end, ";")) ||
            !append_label(&p, end, lr_category_labels[c]) ||
            !append_label(&p, end, lr_region_at(item->key, c)->name))
            return 0;
    }
    *p = 0;
    for (unsigned i = 0; i <= (unsigned)(p - item->name); ++i)
        item->wname[i] = (lr_wchar_t)item->name[i];
    return 1;
}

static const struct lr_label *mixed_name(unsigned key)
{
    struct lr_label **bucket = &lr_labels[key % LR_LABEL_BUCKETS];
    struct lr_label *head = __atomic_load_n(bucket, __ATOMIC_ACQUIRE);
    struct lr_label *fresh = 0;
    do {
        for (struct lr_label *item = head; item; item = item->next) {
            if (item->key == key) {
                if (fresh)
                    free(fresh);
                return item;
            }
        }
        if (!fresh) {
            fresh = static_cast<lr_label *>(malloc(sizeof(*fresh)));
            if (!fresh) {
                *_errno() = 12;
                return 0;
            }
            fresh->key = key;
            if (!compose(fresh)) {
                free(fresh);
                *_errno() = 34;
                return 0;
            }
        }
        fresh->next = head;
    } while (!__atomic_compare_exchange_n(bucket, &head, fresh, 0,
                                           __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE));
    return fresh;
}

static const void *selection_name(int category, unsigned key, int wide)
{
    const struct lr_region *region = lr_region_at(key, category ? category : LR_LC_COLLATE);
    if (category == LR_LC_ALL) {
        for (int c = LR_LC_CTYPE; c <= LR_LC_TIME; ++c) {
            if (lr_region_at(key, c) == region)
                continue;
            const struct lr_label *label = mixed_name(key);
            if (!label)
                return 0;
            return wide ? (const void *)label->wname : label->name;
        }
    }
    return wide ? (const void *)region->wname : region->name;
}

static const void *select_locale(int category, const char *name, int wide)
{
    if ((unsigned)category > LR_LC_TIME) {
        lr_bad_argument(22);
        return 0;
    }
    if (!name)
        return selection_name(category, lr_current_key(), wide);
    unsigned key;
    if (!lr_parse_locale(category, name, &key))
        return 0;
    const void *result = selection_name(category, key, wide);
    if (!result)
        return 0;
    if (lr_region_at(key, LR_LC_TIME)->lcid)
        __atomic_store_n(&lr_date_query, lr_current_language, __ATOMIC_RELEASE);
    return lr_change_locale(category, key) ? result : 0;
}

char *__cdecl setlocale(int category, const char *name)
{
    return (char *)select_locale(category, name, 0);
}

lr_wchar_t *__cdecl _wsetlocale(int category, const lr_wchar_t *name)
{
    char buffer[LR_LOCALE_INPUT];
    if (name && !lr_ascii_name(buffer, name))
        return 0;
    return (lr_wchar_t *)select_locale(category, name ? buffer : 0, 1);
}

/* Fixed regional defaults. The numeric row and monetary
   column are selected independently. Grouping contains a binary group size. */
#ifdef LR_P3_LCONV
#define LR_WIDE_FORMAT(radix, sep, iso, symbol, decimal, thousands, minus) \
    , L##radix, sep, L##iso, symbol, L##decimal, thousands, L"", L##minus
#else
#define LR_WIDE_FORMAT(radix, sep, iso, symbol, decimal, thousands, minus)
#endif
#define LR_NATIONAL(radix, sep, group, wide_sep) { \
    {radix, sep, group, "", "", "", "", "", "", "", 127, 127, 127, 127, 127, 127, 127, 127 \
     LR_WIDE_FORMAT(radix, wide_sep, "", L"", "", L"", "")}, \
    {radix, sep, group, "USD ", "$", ".", ",", "\3", "", "-", 2, 2, 1, 0, 1, 0, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "USD ", L"$", ".", L",", "-")}, \
    {radix, sep, group, "RUB ", "\xf0\xf3\xe1.", ",", "\xa0", "\3", "", "-", 2, 2, 0, 1, 0, 1, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "RUB ", L"\u0440\u0443\u0431.", ",", L"\u00a0", "-")}, \
    {radix, sep, group, "USD ", "$", ".", ",", "\3", "", "-", 2, 2, 1, 0, 1, 0, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "USD ", L"$", ".", L",", "-")}, \
    {radix, sep, group, "RUB ", "\xe2\x82\xbd", ",", "\xc2\xa0", "\3", "", "-", 2, 2, 0, 1, 0, 1, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "RUB ", L"\u20bd", ",", L"\u00a0", "-")}, \
    {radix, sep, group, "JPY ", "\x81\x8f", ".", ",", "\3", "", "-", 0, 0, 1, 0, 1, 0, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "JPY ", L"\uffe5", ".", L",", "-")}, \
    {radix, sep, group, "JPY ", "\xef\xbf\xa5", ".", ",", "\3", "", "-", 0, 0, 1, 0, 1, 0, 1, 1 \
     LR_WIDE_FORMAT(radix, wide_sep, "JPY ", L"\uffe5", ".", L",", "-")} \
}

struct lr_lconv *__cdecl localeconv(void)
{
    static struct lr_lconv profiles[LR_REGION_COUNT][LR_REGION_COUNT] = {
        LR_NATIONAL(".", "", "", L""),
        LR_NATIONAL(".", ",", "\3", L","),
        LR_NATIONAL(",", "\xa0", "\3", L"\u00a0"),
        LR_NATIONAL(".", ",", "\3", L","),
        LR_NATIONAL(",", "\xc2\xa0", "\3", L"\u00a0"),
        LR_NATIONAL(".", ",", "\3", L","),
        LR_NATIONAL(".", ",", "\3", L",")
    };
    unsigned key = lr_current_key();
    return &profiles[lr_region_at(key, LR_LC_NUMERIC) - lr_regions]
                    [lr_region_at(key, LR_LC_MONETARY) - lr_regions];
}
#undef LR_NATIONAL
#undef LR_WIDE_FORMAT

LR_BIND(setlocale);
LR_BIND(_wsetlocale);
LR_BIND(localeconv);
