// SPDX-License-Identifier: MIT
#include "thread_hooks.h"
#include "tls_private.h"

/* Shared by the locale owner and the per-thread detach path. */
unsigned long lr_locale_slot = LR_NO_SLOT;
lr_cleanup_fn lr_tls_cleanup;
lr_shutdown_fn lr_calendar_cleanup;
lr_shutdown_fn lr_stdio_cleanup;
lr_shutdown_fn lr_locale_cleanup;
