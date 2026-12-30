// SPDX-License-Identifier: MIT
#ifndef LONGREACH_STREAM_H
#define LONGREACH_STREAM_H
#include <longreach/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lr_stream lr_stream;
/* Binary disk files. Mode is ASCII in all three entry points. */
lr_stream *__cdecl lr_wfopen(const lr_wchar_t *path, const char *mode);
lr_stream *__cdecl lr_u8fopen(const char *path, const char *mode);
lr_stream *__cdecl lr_fopen(const char *path, const char *mode);
/* Exposes the status of a FILE-backed stream. */
int __cdecl lr_ferror(lr_stream *stream);
/* A borrowed view shares the FILE's registered lock within this image.
   The owner must exclude concurrent close, forget and further use. */
lr_stream *__cdecl lr_stream_view(void *system_file);
/* Before first I/O, delegate positioning to the native FILE when
   sharing it across images or changing its translation mode. */
int __cdecl lr_stream_use_native_position(void *system_file);
/* Before first I/O, opt in only for an exclusively owned binary,
   non-append disk FILE. The caller guarantees its translation mode.
   Failure preserves the current view. ESPIPE means a non-disk device;
   allocation and other failures retain distinct errno values. */
int __cdecl lr_stream_use_binary_position(void *file);
/* Drop a view without closing its FILE. The caller takes back ownership. */
void __cdecl lr_stream_forget(void *system_file);
/* With all users stopped, close owned files, descriptors and cached channels.
   Release borrowed views. For close status use lr_fclose before shutdown. */
void __cdecl lr_stdio_shutdown(void);
/* Transfer ownership of a system msvcrt FILE only on success. */
lr_stream *__cdecl lr_stream_adopt(void *system_file);
/* Transfer a binary, unbuffered CRT descriptor not attached to any FILE. */
lr_stream *__cdecl lr_stream_adopt_fd(int fd);
long long __cdecl lr_seek_fd(lr_stream *stream, long long offset, int origin);
/* Seekable binary files only. Route all later cursor changes through this image. */
int __cdecl lr_fseeki64(lr_stream *stream, long long offset, int origin);
long long __cdecl lr_ftelli64(lr_stream *stream);
int __cdecl lr_lock_file(lr_stream *stream);
int __cdecl lr_unlock_file(lr_stream *stream);
lr_size_t __cdecl lr_fwrite(const void *data, lr_size_t size, lr_size_t count, lr_stream *stream);
lr_size_t __cdecl lr_fread(void *data, lr_size_t size, lr_size_t count, lr_stream *stream);
int __cdecl lr_fseek(lr_stream *stream, long offset, int origin);
int __cdecl lr_fflush(lr_stream *stream);
/* Close with exclusive ownership, after all users have released their locks. */
int __cdecl lr_fclose(lr_stream *stream);

#ifdef __cplusplus
}
#endif
#endif
