// SPDX-License-Identifier: MIT
#ifndef LONGREACH_THREAD_H
#define LONGREACH_THREAD_H
#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned (__stdcall *lr_worker)(void *);
/* The caller owns the returned Windows thread handle. */
void *__cdecl lr_start_thread(lr_worker worker, void *argument);
/* End this thread's participation after its last use of the image.
   Runs TLS destructors, releases borrowed storage and resets the private
   locale to shared mode. The shared locale and other threads stay live. */
void __cdecl lr_thread_detach(void);
/* After joining all workers, release this image's calendar and emulated TLS slots. */
void __cdecl lr_thread_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
