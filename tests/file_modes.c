// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>
#include <longreach/files.h>
#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl native_open(const char *, const char *);
OS int __cdecl native_close(void *);
OS long __cdecl native_tell(void *);
OS int *__cdecl _errno(void);
OS int __cdecl native_open_handle(__INTPTR_TYPE__, int);
OS void *__cdecl native_fdopen(int, const char *);
OS int __stdcall CreatePipe(void **, void **, void *, unsigned long);
OS int __stdcall WriteFile(void *, const void *, unsigned long, unsigned long *, void *);
OS void *__stdcall CreateFileW(const lr_wchar_t *, unsigned long, unsigned long, void *, unsigned long, unsigned long, void *);
OS int __stdcall CloseHandle(void *);
OS int __stdcall DeleteFileW(const lr_wchar_t *);
OS lr_size_t __cdecl fwrite(const void *, lr_size_t, lr_size_t, void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl fflush(void *);
OS int __cdecl fseeko64(void *, long long, int);
OS long long __cdecl ftello64(void *);
OS int __cdecl fgetpos(void *, long long *);
OS int __cdecl fsetpos(void *, const long long *);

static const char name[] = "lr-file-modes.dat";
static const lr_wchar_t wide_name[] = L"lr-file-modes.dat";

static int append_case(void)
{
    void *file = native_open(name, "wb");
    if (!file) return 1;
    int status = fwrite("ABCDEF", 1, 6, file) != 6;
    lr_stream_forget(file);
    if (native_close(file) || status) return 2;
    file = native_open(name, "a+b");
    if (!file) return 3;
    char ch;
    status = fseeko64(file, 0, 0) || fwrite("X", 1, 1, file) != 1 || fflush(file) ||
             ftello64(file) != 7 || fseeko64(file, -1, 1) ||
             fread(&ch, 1, 1, file) != 1 || ch != 'X' || ftello64(file) != 7;
    lr_stream_forget(file);
    if (native_close(file)) return 4;
    return status ? 5 : 0;
}

static int text_case(void)
{
    void *file = native_open(name, "w+t");
    if (!file) return 10;
    int status = fwrite("A\nB\n", 1, 4, file) != 4 || fflush(file) ||
                 ftello64(file) != native_tell(file) || ftello64(file) != 6 || fseeko64(file, 0, 0);
    char bytes[2], ch;
    long long cookie = -1;
    if (!status)
        status = fread(bytes, 1, 2, file) != 2 || bytes[0] != 'A' || bytes[1] != '\n' ||
                 ftello64(file) != native_tell(file) || fgetpos(file, &cookie) ||
                 fread(&ch, 1, 1, file) != 1 || ch != 'B' || fsetpos(file, &cookie) ||
                 fread(&ch, 1, 1, file) != 1 || ch != 'B';
    lr_stream_forget(file);
    if (native_close(file)) return 11;
    return status ? 12 : 0;
}

int __cdecl _fstat64(int, struct lr_stat64 *);
int __cdecl _fstat32(int, struct lr_stat32 *);
int __cdecl _fstat32i64(int, struct lr_stat32i64 *);
int __cdecl _fstat64i32(int, struct lr_stat64i32 *);
OS int __cdecl native_fstatus(int, struct lr_stat64 *);
OS int __cdecl _read(int, void *, unsigned);
OS int __cdecl _close(int);

static int pipe_size(int fd, int expected)
{
    struct lr_stat64 reference, full;
    struct lr_stat32 small;
    struct lr_stat32i64 large;
    struct lr_stat64i32 mixed;
    return native_fstatus(fd, &reference) || reference.st_size != expected ||
           _fstat64(fd, &full) || full.st_size != expected || full.st_mode != reference.st_mode ||
           _fstat32(fd, &small) || small.st_size != expected ||
           _fstat32i64(fd, &large) || large.st_size != expected ||
           _fstat64i32(fd, &mixed) || mixed.st_size != expected;
}

static int pipe_status(void)
{
    void *read, *write;
    if (!CreatePipe(&read, &write, 0, 0)) return 40;
    int fd = native_open_handle((__INTPTR_TYPE__)read, 0x8000);
    if (fd < 0) { CloseHandle(read); CloseHandle(write); return 41; }
    unsigned long written;
    char bytes[3];
    int failed = !WriteFile(write, "abc", 3, &written, 0) || written != 3 ||
                 pipe_size(fd, 3) || _read(fd, bytes, 1) != 1 || bytes[0] != 'a' ||
                 pipe_size(fd, 2) || _read(fd, bytes, 2) != 2 ||
                 bytes[0] != 'b' || bytes[1] != 'c' || pipe_size(fd, 0);
    if (!CloseHandle(write) || pipe_size(fd, 0)) failed = 1;
    if (_close(fd)) return 42;
    return failed ? 43 : 0;
}

static int pipe_case(void)
{
    void *read, *write;
    if (!CreatePipe(&read, &write, 0, 0)) return 20;
    unsigned long written;
    if (!WriteFile(write, "abc", 3, &written, 0) || written != 3 || !CloseHandle(write)) return 21;
    int fd = native_open_handle((__INTPTR_TYPE__)read, 0x8000);
    if (fd < 0) { CloseHandle(read); return 22; }
    void *file = native_fdopen(fd, "rb");
    if (!file) return 23;
    int status = lr_stream_use_binary_position(file) != -1 || *_errno() != 29;
    char bytes[4];
    if (!status)
        status = fread(bytes, 1, 4, file) != 3 || bytes[0] != 'a' || bytes[1] != 'b' || bytes[2] != 'c';
    lr_stream_forget(file);
    if (native_close(file)) return 24;
    return status ? 25 : 0;
}

__declspec(noreturn) void __cdecl file_modes_entry(void)
{
    void *seed = CreateFileW(wide_name, 0xc0000000UL, 0, 0, 1, 0x80, 0);
    if (seed == (void *)-1) exit(30);
    if (!CloseHandle(seed)) exit(31);
    int append = append_case(), text = text_case(), pipe = pipe_case();
    if (!pipe) pipe = pipe_status();
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!DeleteFileW(wide_name) && !append && !text && !pipe) exit(32);
    if (!append && !text && !pipe && puts("Longreach CRT native FILE modes OK") < 0) exit(33);
    exit(append ? append : text ? text : pipe);
}
