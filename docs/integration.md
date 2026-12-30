# Integrating the compatibility layer

Use one complete matching kit. Set _FILE_OFFSET_BITS=64 throughout.
Define _USE_32BIT_TIME_T on i686 only. Define LR_P3_LCONV only for the
152-byte layout. The latter preserves an existing caller ABI spelling.
Include gnu_abi.h after the host file declarations and gnu_lconv.h after
the host locale declarations. Keep the two ABI tags in every linked image.

Pass the application's objects before @link.rsp from the kit directory.
The response lists four project archives followed by two OS import
libraries. Keep competing providers after the intended provider and
audit the final map and all imports. The host supplies its entry point,
initialization, compiler TLS and stack probes. The i686 probe is __alloca
and the AMD64 probe is ___chkstk_ms. No host helper enters a CRT archive.

Use the system malloc/free pair and the system aligned allocation pair.
Only the owner releases an allocation or closes a FILE. The runtime has
no allocator, thread manager, command pipe or printf engine. Route
fprintf, fwprintf, vfprintf and vfwprintf to system msvcrt.dll. Check
caller format specifiers, wide arguments and locale behavior separately.

FILE views, stdio wrappers and file locks remain part of the compact kit.
Before mixing native formatting with adapted I/O on a FILE, call
lr_stream_use_native_position before the first operation. Native positioning
has a signed 32-bit limit. Large tracked binary files require exclusive use
through the adapter. Native formatting does not share the adapter's lock.
Release borrowed views with lr_stream_forget before native close.

Call lr_thread_detach on each participating worker after its last use of
this image, including host TLS destructors that call into it. Restore
private locale changes within pooled tasks. Do not automatically detach
between tasks. After joining all workers and finishing stream use, call
lr_thread_shutdown, lr_stdio_shutdown and lr_locale_shutdown in order on
the owner outside DllMain. Each linked image owns its own state.

The input adapter _sscanf_l and lr_vscan remain required by libc++
num_get for char and wchar_t. They share the project's locale state.
The optional wcsnlen provider must have a single owner in the final link.
Audit MinGW formatting separately. Its inclusion is a toolchain choice.
