// SPDX-License-Identifier: MIT
#include <longreach/character.h>
#include "locale_private.h"

__declspec(dllimport) int __stdcall IsDBCSLeadByteEx(unsigned, unsigned char);

int __cdecl lr_mb_cur_max(void)
{
    return lr_byte_limit(lr_current_ctype());
}

/* C is available before dynamic initialization and remains address-stable
   when a shared or thread-local selection comes back to it. */
const unsigned short lr_initial_class[257] = {
    [1 ... 9] = LR_CONTROL,
    [10 ... 14] = LR_CONTROL | LR_SPACE,
    [15 ... 32] = LR_CONTROL,
    [' ' + 1] = LR_BLANK | LR_SPACE,
    ['!' + 1 ... '/' + 1] = LR_PUNCT,
    ['0' + 1 ... '9' + 1] = LR_DIGIT | LR_HEX,
    [':' + 1 ... '@' + 1] = LR_PUNCT,
    ['A' + 1 ... 'F' + 1] = LR_UPPER | 0x100 | LR_HEX,
    ['G' + 1 ... 'Z' + 1] = LR_UPPER | 0x100,
    ['[' + 1 ... 96 + 1] = LR_PUNCT,
    ['a' + 1 ... 'f' + 1] = LR_LOWER | 0x100 | LR_HEX,
    ['g' + 1 ... 'z' + 1] = LR_LOWER | 0x100,
    ['{' + 1 ... '~' + 1] = LR_PUNCT,
    [128] = LR_CONTROL
};

struct table {
    int state;
    unsigned short flags[257];
};

static struct table tables[LR_REGION_COUNT];

static void prepare(struct table *table, const struct lr_region *region)
{
    /* No system calls while publishing. Each candidate uses one snapshot,
       even if the global locale changes before the first lookup finishes. */
    unsigned long saved = GetLastError();
    struct lr_locale snapshot = {lr_code((unsigned)(region - lr_regions), LR_LC_CTYPE)};
    unsigned short local[256];
    for (unsigned c = 0; c < 256; ++c) {
        if (region->cp == 932 && IsDBCSLeadByteEx(932, (unsigned char)c))
            local[c] = 0x8000;
        else if (region->cp == 65001 && c >= 128)
            local[c] = 0;
        else
            local[c] = (unsigned short)_isctype_l((int)c, 0x1ff, &snapshot);
    }
    SetLastError(saved);

    int expected = 0;
    if (__atomic_compare_exchange_n(&table->state, &expected, 1, 0,
                                    __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
        for (unsigned c = 0; c < 256; ++c)
            table->flags[c + 1] = local[c];
        __atomic_store_n(&table->state, 2, __ATOMIC_RELEASE);
    } else {
        while (__atomic_load_n(&table->state, __ATOMIC_ACQUIRE) != 2)
            __builtin_ia32_pause();
    }
}

const unsigned short *__cdecl lr_ctype_table(void)
{
    const struct lr_region *region = lr_current_ctype();
    if (!region->cp)
        return lr_initial_class + 1;
    struct table *table = tables + (region - lr_regions);
    if (__atomic_load_n(&table->state, __ATOMIC_ACQUIRE) != 2)
        prepare(table, region);
    return table->flags + 1;
}
