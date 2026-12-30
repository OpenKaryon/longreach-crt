// SPDX-License-Identifier: MIT
#ifndef LONGREACH_MEMORY_H
#define LONGREACH_MEMORY_H
#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef LR_MEMORY_INDIRECT
#define LR_MEMORY_API __declspec(dllimport)
#else
#define LR_MEMORY_API
#endif

LR_MEMORY_API void *__cdecl _aligned_malloc(lr_size_t bytes, lr_size_t alignment);
LR_MEMORY_API void __cdecl _aligned_free(void *block);
LR_MEMORY_API int __cdecl memmove_s(void *out, lr_size_t capacity, const void *input, lr_size_t bytes);
LR_MEMORY_API int __cdecl strerror_s(char *out, lr_size_t capacity, int code);

#undef LR_MEMORY_API

#ifdef __cplusplus
}
#endif
#endif
