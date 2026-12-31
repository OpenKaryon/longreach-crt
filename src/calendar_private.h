// SPDX-License-Identifier: MIT
#ifndef LONGREACH_CALENDAR_PRIVATE_H
#define LONGREACH_CALENDAR_PRIVATE_H
#include <longreach/time.h>

#ifdef __cplusplus
extern "C" {
#endif

struct lr_calendar_data {
    struct lr_tm calendar;
    char text[26];
    lr_wchar_t wide[26];
    int length_prefix, unit_prefix;
    char *token_next; /* Borrowed from the current strtok caller. */
    void *native_locale_cache; /* Owned single-block localeconv view. */
};

struct lr_calendar_data *lr_thread_calendar(void);
char **lr_token_cursor(void);
void **lr_native_locale_storage(void);

static inline struct lr_tm *lr_borrow_calendar(void)
{
    struct lr_calendar_data *state = lr_thread_calendar();
    return state ? &state->calendar : 0;
}

#ifdef __cplusplus
}
#endif
#endif
