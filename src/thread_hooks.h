// SPDX-License-Identifier: MIT
#ifndef LONGREACH_THREAD_HOOKS_H
#define LONGREACH_THREAD_HOOKS_H

#ifdef __cplusplus
extern "C" {
#endif

enum lr_phase { LR_DESTROY_TLS, LR_DETACH_TLS, LR_DISCARD_TLS, LR_CLOSE_TLS };
typedef void (*lr_cleanup_fn)(enum lr_phase);
extern lr_cleanup_fn lr_tls_cleanup;

/* Each subsystem publishes a shutdown function on first use. These
   pointers keep unused archive members out of the EXE startup path. */
typedef void (__cdecl *lr_shutdown_fn)(void);
extern lr_shutdown_fn lr_calendar_cleanup;
extern lr_shutdown_fn lr_stdio_cleanup;
extern lr_shutdown_fn lr_locale_cleanup;

static inline void lr_notify_shutdown(lr_shutdown_fn *binding)
{
    lr_shutdown_fn cleanup = __atomic_load_n(binding, __ATOMIC_ACQUIRE);
    if (cleanup)
        cleanup();
}

/* Keep calendar and startup clients independent of compiler TLS helpers. */
static inline void lr_notify_tls(enum lr_phase phase)
{
    lr_cleanup_fn cleanup = __atomic_load_n(&lr_tls_cleanup, __ATOMIC_ACQUIRE);
    if (cleanup)
        cleanup(phase);
}

#ifdef __cplusplus
}
#endif
#endif
