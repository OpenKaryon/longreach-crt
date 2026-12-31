// SPDX-License-Identifier: MIT
#include <longreach/memory.h>
#include "parameter_private.h"

extern "C" __declspec(dllimport) void *__cdecl memmove(void *, const void *, lr_size_t);
extern "C" __declspec(dllimport) char *__cdecl strerror(int);

extern "C" int __cdecl memmove_s(void *out, lr_size_t capacity, const void *input, lr_size_t bytes)
{
    if (!bytes)
        return 0;
    if (!out || !input)
        return lr_bad_argument(22);
    if (bytes > capacity)
        return lr_bad_argument(34);
    memmove(out, input, bytes);
    return 0;
}

extern "C" int __cdecl strerror_s(char *out, lr_size_t capacity, int code)
{
    if (!out || !capacity)
        return lr_bad_argument(22);
    const char *text = strerror(code);
    if (!text) {
        out[0] = 0;
        return *_errno() = 22;
    }
    lr_size_t length = 0;
    while (length < capacity - 1 && text[length])
        ++length;
    memmove(out, text, length);
    out[length] = 0;
    return 0;
}
