// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>
#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl native_open(const char *, const char *);
OS int __cdecl native_close(void *);
OS void *__stdcall CreateFileW(const lr_wchar_t *, unsigned long, unsigned long, void *, unsigned long, unsigned long, void *);
OS int __stdcall DeviceIoControl(void *, unsigned long, void *, unsigned long, void *, unsigned long, unsigned long *, void *);
OS int __stdcall CloseHandle(void *);
OS int __stdcall DeleteFileW(const lr_wchar_t *);
OS int __cdecl _fseeki64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);
OS int __cdecl fgetpos(void *, long long *);
OS int __cdecl fsetpos(void *, const long long *);
OS int __cdecl fputc(int, void *);
OS int __cdecl fgetc(void *);
OS int __cdecl ungetc(int, void *);
OS int __cdecl fflush(void *);
OS void __cdecl _lock_file(void *);
OS void __cdecl _unlock_file(void *);

static const lr_wchar_t name[] = L"lr-binary-large.dat";

static int exercise(void *file)
{
    const long long offsets[2] = {2147483659LL, 4294967333LL};
    if (lr_stream_use_binary_position(file)) return 1;
    for (unsigned i = 0; i < 2; ++i) {
        if (_fseeki64(file, offsets[i], 0)) return 2;
        long long cookie;
        if (fgetpos(file, &cookie) || cookie != offsets[i]) return 3;
        _lock_file(file);
        int written = fputc('A' + (int)i, file);
        long long position = _ftelli64(file);
        _unlock_file(file);
        if (written != 'A' + (int)i || position != offsets[i] + 1 || fflush(file)) return 4;
        if (fsetpos(file, &cookie) || fgetc(file) != 'A' + (int)i) return 5;
        if (ungetc('Q', file) != 'Q' || _ftelli64(file) != offsets[i] ||
            fgetc(file) != 'Q' || fflush(file) || _ftelli64(file) != offsets[i] + 1) return 6;
        if (_fseeki64(file, -1, 1) || fgetc(file) != 'A' + (int)i) return 7;
    }
    return 0;
}

__declspec(noreturn) void __cdecl binary_large_entry(void)
{
    void *seed = CreateFileW(name, 0xc0000000UL, 0, 0, 1, 0x80, 0);
    if (seed == (void *)-1) exit(20);
    unsigned long used;
    int sparse = DeviceIoControl(seed, 0x900c4, 0, 0, 0, 0, &used, 0);
    if (!CloseHandle(seed) || !sparse) { DeleteFileW(name); exit(21); }
    void *file = native_open("lr-binary-large.dat", "w+b");
    int status = file ? exercise(file) : 22;
    if (file) {
        lr_stream_forget(file);
        if (native_close(file) && !status) status = 23;
    }
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!DeleteFileW(name) && !status) status = 24;
    if (!status && puts("Longreach CRT large binary FILE OK") < 0) status = 25;
    exit(status);
}
