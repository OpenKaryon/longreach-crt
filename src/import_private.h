// SPDX-License-Identifier: MIT
#ifndef LONGREACH_IMPORT_PRIVATE_H
#define LONGREACH_IMPORT_PRIVATE_H
/* A static, typed pointer for clients compiled with dllimport.
   Clang's asm label supplies the complete external COFF spelling. */
#ifdef __i386__
#define LR_COFF_IMPORT "__imp__"
#else
#define LR_COFF_IMPORT "__imp_"
#endif

#ifdef __cplusplus
#define LR_SLOT_LINKAGE extern "C" constinit
#else
#define LR_SLOT_LINKAGE
#endif

#define LR_ALIAS(name, function) \
    LR_SLOT_LINKAGE __typeof__(&function) const lr_pointer##function \
        __asm__(LR_COFF_IMPORT #name) = &function
#define LR_BIND(function) LR_ALIAS(function, function)
#endif
