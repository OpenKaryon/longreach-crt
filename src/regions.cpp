// SPDX-License-Identifier: MIT
#include "locale_private.h"

#define REGION(name, lcid, cp) {name, L##name, lcid, cp}
constinit const lr_region lr_regions[] = {
    REGION("C", 0, 0),
    REGION("en-US.1252", 0x0409, 1252),
    REGION("ru-RU.1251", 0x0419, 1251),
    REGION("en-US.UTF-8", 0x0409, 65001),
    REGION("ru-RU.UTF-8", 0x0419, 65001),
    REGION("ja-JP.932", 0x0411, 932),
    REGION("ja-JP.UTF-8", 0x0411, 65001)
};
#undef REGION

static_assert(sizeof(lr_regions) / sizeof(*lr_regions) == LR_REGION_COUNT, "region count");

constinit const char *const lr_category_labels[] = {
    "", "LC_COLLATE=", "LC_CTYPE=", "LC_MONETARY=", "LC_NUMERIC=", "LC_TIME="
};
