// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl fputws(const lr_wchar_t *, void *);
OS lr_wchar_t *__cdecl fgetws(lr_wchar_t *, int, void *);
OS lr_size_t __cdecl fwrite(const void *, lr_size_t, lr_size_t, void *);
OS int __cdecl _fseeki64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);

static const lr_wchar_t text[] = {L'A', 0xffff, L'B', L'\n', L'Z', 0xffff, L'C', 0};

static int lines(void *file)
{
    lr_wchar_t out[10];
    if (!fgetws(out, 10, file) || _ftelli64(file) != 8)
        return 1;
    for (unsigned i = 0; i < 4; ++i)
        if (out[i] != text[i])
            return 2;
    if (out[4] || !fgetws(out, 10, file) || _ftelli64(file) != 14)
        return 3;
    for (unsigned i = 0; i < 3; ++i)
        if (out[i] != text[4 + i])
            return 4;
    return out[3] || fgetws(out, 10, file) ? 5 : 0;
}

static int output_case(void)
{
    void *file = tmpfile();
    if (!file || lr_stream_use_binary_position(file) || _fseeki64(file, 0, 0))
        return 10;
    int status = fputws(text, file) < 0 || _ftelli64(file) != 14 ? 11 : 0;
    if (!status && _fseeki64(file, 0, 0))
        status = 12;
    if (!status)
        status = lines(file);
    lr_stream_forget(file);
    if (native_close(file) && !status)
        status = 13;
    return status;
}

static int input_case(void)
{
    void *file = tmpfile();
    if (!file || lr_stream_use_binary_position(file) ||
        fwrite(text, sizeof(*text), 7, file) != 7 || _fseeki64(file, 0, 0))
        return 20;
    int status = lines(file);
    lr_stream_forget(file);
    if (native_close(file) && !status)
        status = 21;
    return status;
}

__declspec(noreturn) void __cdecl stdio_lines_entry(void)
{
    int output = output_case();
    int input = input_case();
    if (output)
        puts("Longreach CRT wide output failed");
    if (input)
        puts("Longreach CRT wide input failed");
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!output && !input && puts("Longreach CRT wide lines OK") < 0)
        exit(30);
    exit(output ? output : input);
}
