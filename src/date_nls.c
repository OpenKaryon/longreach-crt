// SPDX-License-Identifier: MIT
#include "date_private.h"
#include "locale_private.h"
#include "zone_private.h"

__declspec(dllimport) int __stdcall GetLocaleInfoW(unsigned long, unsigned long, lr_wchar_t *, int);
__declspec(dllimport) int __stdcall GetDateFormatW(
    unsigned long, unsigned long, const struct lr_system_time *, const lr_wchar_t *, lr_wchar_t *, int);
__declspec(dllimport) int __stdcall GetTimeFormatW(
    unsigned long, unsigned long, const struct lr_system_time *, const lr_wchar_t *, lr_wchar_t *, int);

static int regional(unsigned long id, unsigned code, int compact, const struct lr_tm *t,
                    lr_wchar_t *out, int size)
{
    const unsigned long defaults = 0x80000000UL; /* LOCALE_NOUSEROVERRIDE */
    unsigned info;
    switch (code) {
    case 'a': case 'A':
        /* Windows starts the name table on Monday, struct tm on Sunday. */
        info = (code == 'A' ? 42 : 49) + (t->tm_wday + 6) % 7;
        break;
    case 'b': case 'B':
        info = (code == 'B' ? 56 : 68) + t->tm_mon;
        break;
    case 'p':
        info = t->tm_hour < 12 ? 40 : 41;
        break;
    default: {
        struct lr_system_time local = {
            t->tm_year + 1900, t->tm_mon + 1, t->tm_wday, t->tm_mday,
            t->tm_hour, t->tm_min, t->tm_sec, 0
        };
        if (code == 'X')
            return GetTimeFormatW(id, defaults, &local, 0, out, size);
        return GetDateFormatW(id, defaults | (compact ? 2 : 1), &local, 0, out, size);
    }
    }
    return GetLocaleInfoW(id, defaults | info, out, size);
}

int lr_date_language_for(unsigned key, struct lr_date_language *out)
{
    const struct lr_region *region = lr_region_at(key, LR_LC_TIME);
    if (!region->lcid)
        return 0;
    out->lcid = region->lcid;
    out->cp = region->cp;
    out->field = regional;
    return 1;
}

int lr_current_language(struct lr_date_language *out)
{
    return lr_date_language_for(lr_current_key(), out);
}
