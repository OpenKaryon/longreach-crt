// SPDX-License-Identifier: MIT
#include <longreach/character.h>
#include "import_private.h"

/* In the legacy data profile both globals have to be readable before
   the first function call, including reads from C++ initialization. */
unsigned short *_pctype = const_cast<unsigned short *>(lr_initial_class.flags + 1);
int __mb_cur_max = 1;
LR_BIND(_pctype);
LR_BIND(__mb_cur_max);

static void reset_character_data(void)
{
    _pctype = const_cast<unsigned short *>(lr_initial_class.flags + 1);
    __mb_cur_max = 1;
}

static void publish_character_data(unsigned key)
{
    if (!(key & lr_code(7, LR_LC_CTYPE))) {
        reset_character_data();
        return;
    }
    /* The MinGW data declarations have mutable types. The supported ABI
       is read-only. The underlying per-region arrays outlive all readers. */
    _pctype = (unsigned short *)lr_ctype_table();
    __mb_cur_max = lr_mb_cur_max();
}
