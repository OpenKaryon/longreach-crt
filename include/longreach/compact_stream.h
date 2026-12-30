// SPDX-License-Identifier: MIT
#ifndef LONGREACH_COMPACT_STREAM_H
#define LONGREACH_COMPACT_STREAM_H
#ifdef __cplusplus
extern "C" {
#endif

/* Mark a system FILE before mixing native and adapted calls. */
int __cdecl lr_stream_use_native_position(void *file);
/* Before first I/O, opt in only for an exclusively owned binary,
   non-append disk FILE. The caller guarantees its translation mode.
   Failure preserves the current view. ESPIPE means a non-disk device;
   allocation and other failures retain distinct errno values. */
int __cdecl lr_stream_use_binary_position(void *file);
/* Release only the view before native close by the owner. */
void __cdecl lr_stream_forget(void *file);
void __cdecl lr_stdio_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
