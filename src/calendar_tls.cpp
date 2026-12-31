// SPDX-License-Identifier: MIT
#include <longreach/thread.h>
#include "calendar_private.h"
#include "owner.hpp"
#include "tls_private.h"
#include "thread_hooks.h"

extern "C" __declspec(dllimport) void *__cdecl malloc(lr_size_t);
extern "C" __declspec(dllimport) void __cdecl free(void *);

constinit unsigned long lr_calendar_slot = LR_NO_SLOT;

static void release_record(unsigned long slot)
{
    auto *value = static_cast<lr_calendar_data *>(TlsGetValue(slot));
    if (value && TlsSetValue(slot, 0)) {
        free(value->native_locale_cache);
        free(value);
    }
}

static void __cdecl close_calendar(void)
{
    unsigned long slot = __atomic_exchange_n(&lr_calendar_slot, LR_NO_SLOT, __ATOMIC_ACQ_REL);
    if (slot != LR_NO_SLOT) {
        release_record(slot);
        TlsFree(slot);
    }
}

lr_calendar_data *lr_thread_calendar(void)
{
    unsigned long saved = GetLastError();
    unsigned long slot = lr_ensure_slot(&lr_calendar_slot);
    if (slot == LR_NO_SLOT)
        return 0;
    auto *value = static_cast<lr_calendar_data *>(TlsGetValue(slot));
    if (!value) {
        __atomic_store_n(&lr_calendar_cleanup, close_calendar, __ATOMIC_RELEASE);
        Owner<lr_calendar_data, free> pending(static_cast<lr_calendar_data *>(malloc(sizeof(*value))));
        value = pending.get();
        if (!value)
            return nullptr;
        value->length_prefix = 0;
        value->unit_prefix = 0;
        value->token_next = nullptr;
        value->native_locale_cache = nullptr;
        if (!TlsSetValue(slot, value))
            return nullptr;
        value = pending.release();
    }
    SetLastError(saved);
    return value;
}

/* Keep the new field behind a separate link name. A string adapter
   cannot accidentally use an older, smaller per-thread allocation. */
char **lr_token_cursor(void)
{
    lr_calendar_data *record = lr_thread_calendar();
    return record ? &record->token_next : 0;
}

/* A separate symbol prevents reuse of an older, smaller TLS record. */
void **lr_native_locale_storage(void)
{
    lr_calendar_data *record = lr_thread_calendar();
    return record ? &record->native_locale_cache : 0;
}

static void detach(enum lr_phase phase)
{
    unsigned long saved = GetLastError();
    lr_notify_tls(phase);
    /* Destructors can use or initialize either slot. Only the image
       owner can return the index after joining all workers. */
    if (phase == LR_CLOSE_TLS) {
        close_calendar();
    } else {
        unsigned long slot = __atomic_load_n(&lr_calendar_slot, __ATOMIC_ACQUIRE);
        if (slot != LR_NO_SLOT)
            release_record(slot);
    }
    unsigned long locale = __atomic_load_n(&lr_locale_slot, __ATOMIC_ACQUIRE);
    if (locale != LR_NO_SLOT && TlsGetValue(locale))
        TlsSetValue(locale, 0);
    SetLastError(saved);
}

extern "C" void __cdecl lr_thread_detach(void)
{
    detach(LR_DETACH_TLS);
}

extern "C" void lr_discard_thread(void)
{
    detach(LR_DISCARD_TLS);
}

extern "C" void __cdecl lr_thread_shutdown(void)
{
    detach(LR_CLOSE_TLS);
}
