// SPDX-License-Identifier: MIT
#ifndef LONGREACH_LOCALE_PRIVATE_H
#define LONGREACH_LOCALE_PRIVATE_H
#include <longreach/locale.h>
#include "tls_private.h"

#ifdef __cplusplus
extern "C" {
#endif

struct lr_region {
    const char *name;
    const lr_wchar_t *wname;
    unsigned long lcid;
    unsigned cp;
};

/* Three bits per category. A single atomic read captures all five choices.
   Region zero is C. A thread slot uses zero for inheritance and key + 1
   for an override, including a private all-C setting. */
struct lr_locale {
    unsigned key;
};

enum { LR_REGION_COUNT = 7, LR_LOCALE_NAME = 128, LR_LOCALE_INPUT = 224 };
#ifdef __cplusplus
static_assert(LR_REGION_COUNT <= 8 && LR_LC_TIME == 5, "locale key layout");
#else
_Static_assert(LR_REGION_COUNT <= 8 && LR_LC_TIME == 5, "locale key layout");
#endif
struct lr_class_table { unsigned short flags[257]; };
extern const struct lr_class_table lr_initial_class;
extern const struct lr_region lr_regions[];
extern const char *const lr_category_labels[];
/* Composite names are immutable until the image is shut down. */
struct lr_label {
    struct lr_label *next;
    unsigned key;
    char name[LR_LOCALE_NAME];
    lr_wchar_t wname[LR_LOCALE_NAME];
};
enum { LR_LABEL_BUCKETS = 61 };
extern struct lr_label *lr_labels[LR_LABEL_BUCKETS];
int lr_parse_locale(int category, const char *name, unsigned *key);
lr_locale_t lr_copy_locale(unsigned key);

/* Every supported name and category label is ASCII. */
static inline int lr_ascii_name(char out[LR_LOCALE_INPUT], const lr_wchar_t *src)
{
    for (unsigned i = 0; i < LR_LOCALE_INPUT && src[i] <= 127; ++i) {
        out[i] = (char)src[i];
        if (!out[i])
            return 1;
    }
    return 0;
}

static inline unsigned lr_shift(int category)
{
    return 3u * (category - 1);
}

static inline unsigned lr_code(unsigned index, int category)
{
    return index << lr_shift(category);
}

static inline const struct lr_region *lr_region_at(unsigned key, int category)
{
    return &lr_regions[(key >> lr_shift(category)) & 7];
}

extern unsigned lr_global_key;
unsigned lr_thread_key(unsigned long index);
unsigned lr_current_key(void);
int lr_change_locale(int category, unsigned key);
int lr_wide_properties(lr_wint_t c, lr_locale_t locale);

static inline const struct lr_region *lr_category(lr_locale_t locale, int category)
{
    return lr_region_at(locale ? locale->key : lr_current_key(), category);
}

static inline int lr_byte_limit(const struct lr_region *region)
{
    return region->cp == 65001 ? 4 : region->cp == 932 ? 2 : 1;
}

static inline const struct lr_region *lr_current_ctype(void)
{
    return lr_category(0, LR_LC_CTYPE);
}

static inline const struct lr_region *lr_ctype(lr_locale_t locale)
{
    return lr_category(locale, LR_LC_CTYPE);
}

#ifdef __cplusplus
}
#endif
#endif
