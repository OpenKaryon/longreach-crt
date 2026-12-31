// SPDX-License-Identifier: MIT
#ifndef LONGREACH_DATE_PRIVATE_H
#define LONGREACH_DATE_PRIVATE_H
#include <longreach/calendar.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A named LC_TIME provider writes one UTF-16 field including its terminator.
   Passing no provider keeps the C formatter independent of locale lookups. */
struct lr_date_language {
    unsigned long lcid;
    unsigned cp;
    int (*field)(unsigned long, unsigned, int, const struct lr_tm *, lr_wchar_t *, int);
};

typedef int (*lr_date_lookup)(struct lr_date_language *);
extern lr_date_lookup lr_date_query;
int lr_current_language(struct lr_date_language *);
int lr_date_language_for(unsigned, struct lr_date_language *);

lr_size_t lr_format_date(void *, lr_size_t, const void *, const struct lr_tm *, int,
                         const struct lr_date_language *);

#ifdef __cplusplus
}
#endif
#endif
