// SPDX-License-Identifier: MIT
extern "C" lr_size_t __cdecl wcsnlen(const lr_wchar_t *text, lr_size_t bound)
{
    lr_size_t used = 0;
    while (used < bound && text[used])
        ++used;
    return used;
}
