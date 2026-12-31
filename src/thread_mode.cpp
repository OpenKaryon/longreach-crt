// SPDX-License-Identifier: MIT
#include "locale_private.h"
#include "thread_hooks.h"
#ifdef LR_IMAGE_CHARACTERS
#include "character_data.inc"
#endif

extern "C" __declspec(dllimport) int *__cdecl _errno(void);
extern "C" __declspec(dllimport) void __cdecl free(void *);

constinit lr_label *lr_labels[LR_LABEL_BUCKETS]{};

int lr_change_locale(int category, unsigned key)
{
    __atomic_store_n(&lr_locale_cleanup, lr_locale_shutdown, __ATOMIC_RELEASE);
    unsigned long index = __atomic_load_n(&lr_locale_slot, __ATOMIC_ACQUIRE);
    unsigned encoded = lr_thread_key(index);
    unsigned keep = category == LR_LC_ALL ? 0 : ~lr_code(7, category);
    if (encoded) {
        unsigned next = ((encoded - 1) & keep) | key;
        return TlsSetValue(index, (void *)(lr_uintptr_t)(next + 1));
    }
    unsigned before = __atomic_load_n(&lr_global_key, __ATOMIC_ACQUIRE);
    while (!__atomic_compare_exchange_n(&lr_global_key, &before, (before & keep) | key,
                                         0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        /* Reapply the category update to the latest global selection. */
    }
#ifdef LR_IMAGE_CHARACTERS
    /* Only the shared path reaches this point. Private overrides never
       republish global data. The host serializes image locale changes. */
    if (category == LR_LC_ALL || category == LR_LC_CTYPE)
        publish_character_data(key);
#endif
    return 1;
}

extern "C" void __cdecl lr_locale_shutdown(void)
{
    unsigned long index = __atomic_exchange_n(&lr_locale_slot, LR_NO_SLOT, __ATOMIC_ACQ_REL);
    if (index != LR_NO_SLOT)
        TlsFree(index);
    __atomic_store_n(&lr_global_key, 0, __ATOMIC_RELEASE);
#ifdef LR_IMAGE_CHARACTERS
    reset_character_data();
#endif
    /* All users have stopped. No reads may overlap image shutdown. */
    for (unsigned i = 0; i < LR_LABEL_BUCKETS; ++i) {
        while (lr_labels[i]) {
            lr_label *item = lr_labels[i];
            lr_labels[i] = item->next;
            free(item);
        }
    }
}

extern "C" int __cdecl _configthreadlocale(int mode)
{
    if (mode != 0 && mode != _ENABLE_PER_THREAD_LOCALE && mode != _DISABLE_PER_THREAD_LOCALE) {
        _invalid_parameter_handler callback = _get_invalid_parameter_handler();
        if (callback)
            callback(0, 0, 0, 0, 0);
        *_errno() = 22;
        return -1;
    }
    unsigned long saved = GetLastError();
    __atomic_store_n(&lr_locale_cleanup, lr_locale_shutdown, __ATOMIC_RELEASE);
    unsigned long index = lr_ensure_slot(&lr_locale_slot);
    if (index == LR_NO_SLOT)
        return -1;
    int previous = TlsGetValue(index) ? _ENABLE_PER_THREAD_LOCALE : _DISABLE_PER_THREAD_LOCALE;
    if (mode && mode != previous) {
        unsigned encoded = mode == _ENABLE_PER_THREAD_LOCALE ?
            __atomic_load_n(&lr_global_key, __ATOMIC_ACQUIRE) + 1 : 0;
        if (!TlsSetValue(index, (void *)(lr_uintptr_t)encoded))
            return -1;
    }
    SetLastError(saved);
    return previous;
}
