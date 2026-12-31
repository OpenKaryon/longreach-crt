// SPDX-License-Identifier: MIT
#include <longreach/character.h>
#include "locale_private.h"

extern "C" __declspec(dllimport) int __stdcall IsDBCSLeadByteEx(unsigned, unsigned char);

extern "C" int __cdecl lr_mb_cur_max(void)
{
    return lr_byte_limit(lr_current_ctype());
}

/* C is available before dynamic initialization and remains address-stable
   when a shared or thread-local selection comes back to it. */
static consteval lr_class_table initial_classes()
{
    lr_class_table result{};
    for (unsigned c = 0; c < 128; ++c) {
        auto& flags = result.flags[c + 1];  // Index zero belongs to EOF.
        if (c < 32 || c == 127)
            flags = LR_CONTROL;
        else if (c == ' ')
            flags = LR_BLANK;
        else if (c >= '0' && c <= '9')
            flags = LR_DIGIT | LR_HEX;
        else if (c >= 'A' && c <= 'Z')
            flags = LR_UPPER | 0x100 | (c <= 'F' ? LR_HEX : 0);
        else if (c >= 'a' && c <= 'z')
            flags = LR_LOWER | 0x100 | (c <= 'f' ? LR_HEX : 0);
        else
            flags = LR_PUNCT;
        if (c == ' ' || (c >= 9 && c <= 13))
            flags |= LR_SPACE;
    }
    return result;
}

static_assert(sizeof(lr_class_table) == 257 * sizeof(unsigned short));
constinit const lr_class_table lr_initial_class = initial_classes();

struct table {
    int state;
    unsigned short flags[257];
};

static struct table tables[LR_REGION_COUNT];

static void prepare(struct table *table, const lr_region *region)
{
    /* No system calls while publishing. Each candidate uses one snapshot,
       even if the global locale changes before the first lookup finishes. */
    unsigned long saved = GetLastError();
    lr_locale snapshot = {lr_code((unsigned)(region - lr_regions), LR_LC_CTYPE)};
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

extern "C" const unsigned short *__cdecl lr_ctype_table(void)
{
    const lr_region *region = lr_current_ctype();
    if (!region->cp)
        return lr_initial_class.flags + 1;
    struct table *table = tables + (region - lr_regions);
    if (__atomic_load_n(&table->state, __ATOMIC_ACQUIRE) != 2)
        prepare(table, region);
    return table->flags + 1;
}
