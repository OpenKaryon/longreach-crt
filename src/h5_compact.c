// SPDX-License-Identifier: MIT
#include <longreach/base.h>
#include <longreach/memory.h>
#include "import_private.h"

/* Keep the compatibility slots independent of the host allocation pair. */
LR_BIND(_set_invalid_parameter_handler);
LR_BIND(memmove_s);
