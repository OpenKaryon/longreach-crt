// SPDX-License-Identifier: MIT
#include "thread_hooks.h"
#include "tls_private.h"

/* Shared by the locale owner and the per-thread detach path. */
constinit unsigned long lr_locale_slot = LR_NO_SLOT;
constinit lr_cleanup_fn lr_tls_cleanup = nullptr;
constinit lr_shutdown_fn lr_calendar_cleanup = nullptr;
constinit lr_shutdown_fn lr_stdio_cleanup = nullptr;
constinit lr_shutdown_fn lr_locale_cleanup = nullptr;
