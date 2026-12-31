// SPDX-License-Identifier: MIT
#include "scan_engine.inc"

extern "C" int __cdecl _sscanf_l(const char *text, const char *format, lr_locale_t locale, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, locale);
    int assigned = lr_vscan(text, format, 0, locale, args);
    __builtin_va_end(args);
    return assigned;
}
