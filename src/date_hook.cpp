// SPDX-License-Identifier: MIT
#include "date_private.h"

/* Standalone C formatting need not pull in the Windows NLS provider.
   The implicit adapter installs this hook before publishing named LC_TIME. */
constinit lr_date_lookup lr_date_query = nullptr;
