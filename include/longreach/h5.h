// SPDX-License-Identifier: MIT
#ifndef LONGREACH_H5_H
#define LONGREACH_H5_H

/* H5 keeps thread creation and compiler TLS with the host. */
#ifdef __cplusplus
extern "C" {
#endif

/* On each participating host worker, after its last use of this image. */
void __cdecl lr_thread_detach(void);

/* On the owner thread outside DllMain, after all workers have joined.
   Follow with lr_stdio_shutdown and lr_locale_shutdown before unloading. */
void __cdecl lr_thread_shutdown(void);
/* Keep owner cleanup usable alongside native FILE and _locale_t headers. */
void __cdecl lr_stdio_shutdown(void);
void __cdecl lr_locale_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
