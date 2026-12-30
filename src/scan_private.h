// SPDX-License-Identifier: MIT
#ifndef LONGREACH_SCAN_PRIVATE_H
#define LONGREACH_SCAN_PRIVATE_H
#include <longreach/locale.h>

int lr_vscan(const void *src, const void *pattern, int wide, lr_locale_t locale,
             __builtin_va_list source);
#endif
