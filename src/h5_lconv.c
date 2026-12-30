// SPDX-License-Identifier: MIT
/* Keep the three entry points together so localeconv observes the same
   per-image selection as both forms of setlocale. */
#include <longreach/implicit.h>
#include "import_private.h"
#include "locale_private.h"

_Static_assert(sizeof(struct lr_lconv) == 152, "H5 MinGW-w64 13 AMD64");
#include "implicit_locale.inc"
