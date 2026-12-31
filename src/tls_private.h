// SPDX-License-Identifier: MIT
#ifndef LONGREACH_TLS_PRIVATE_H
#define LONGREACH_TLS_PRIVATE_H

#ifdef __cplusplus
extern "C" {
#endif

#define LR_NO_SLOT (~0UL)
extern unsigned long lr_locale_slot;
extern unsigned long lr_calendar_slot;
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
__declspec(dllimport) void __stdcall SetLastError(unsigned long);
__declspec(dllimport) unsigned long __stdcall TlsAlloc(void);
__declspec(dllimport) int __stdcall TlsFree(unsigned long);
__declspec(dllimport) void *__stdcall TlsGetValue(unsigned long);
__declspec(dllimport) int __stdcall TlsSetValue(unsigned long, void *);

static inline unsigned long lr_ensure_slot(unsigned long *slot)
{
    unsigned long index = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (index == LR_NO_SLOT) {
        unsigned long fresh = TlsAlloc();
        if (fresh == LR_NO_SLOT)
            return LR_NO_SLOT;
        if (__atomic_compare_exchange_n(slot, &index, fresh, 0,
                                        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
            return fresh;
        TlsFree(fresh);
    }
    return index;
}

#ifdef __cplusplus
}
#endif
#endif
