// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl native_putws(const lr_wchar_t *, void *);
OS lr_wchar_t *__cdecl native_getws(lr_wchar_t *, int, void *);
OS int __cdecl feof(void *);
OS int __cdecl ferror(void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl fputws(const lr_wchar_t *, void *);
OS lr_wchar_t *__cdecl fgetws(lr_wchar_t *, int, void *);
OS lr_size_t __cdecl fwrite(const void *, lr_size_t, lr_size_t, void *);
OS int __cdecl _fseeki64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);

int __cdecl getc(void *);
int __cdecl putc(int, void *);

static int narrow(void)
{
    void *file = tmpfile();
    if (!file || lr_stream_use_binary_position(file)) return 42;
    char bytes[2];
    int failed = putc('A', file) != 'A' || _ftelli64(file) != 1 ||
                 fwrite("BC", 1, 2, file) != 2 || _ftelli64(file) != 3 ||
                 _fseeki64(file, 0, 0) || getc(file) != 'A' || _ftelli64(file) != 1 ||
                 fread(bytes, 1, 2, file) != 2 || _ftelli64(file) != 3 ||
                 bytes[0] != 'B' || bytes[1] != 'C';
    lr_stream_forget(file);
    return native_close(file) || failed ? 43 : 0;
}

unsigned short __cdecl getwc(void *);
unsigned short __cdecl putwc(lr_wchar_t, void *);
static unsigned short (__cdecl *volatile read_one)(void *) = &getwc;
static unsigned short (__cdecl *volatile write_one)(lr_wchar_t, void *) = &putwc;

static int aliases(void)
{
    void *file = tmpfile();
    if (!file || lr_stream_use_binary_position(file)) return 40;
    int failed = write_one('A', file) != 'A' || _ftelli64(file) != 2 ||
                 _fseeki64(file, 0, 0) || read_one(file) != 'A' || _ftelli64(file) != 2;
    lr_stream_forget(file);
    return native_close(file) || failed ? 41 : 0;
}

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

/* Unknown borrowed FILEs use native positioning. Compare the ambiguous
   0xffff case against this OS rather than assuming a specific WEOF policy. */
struct observation {
    int result, error, eof;
    long long position;
    lr_wchar_t units[10];
};

static int observe(int native, int writing, struct observation *out)
{
    void *file = tmpfile();
    if (!file)
        return 1;
    int status = 0;
    if (writing) {
        out->result = (native ? native_putws(text, file) : fputws(text, file)) < 0;
    } else if (fwrite(text, sizeof(*text), 7, file) != 7 || _fseeki64(file, 0, 0)) {
        status = 1;
    } else {
        out->result = (native ? native_getws(out->units, 10, file)
                              : fgetws(out->units, 10, file)) != 0;
    }
    out->error = ferror(file);
    out->eof = feof(file);
    out->position = _ftelli64(file);
    if (out->position < 0 || out->position > 14)
        status = 1;
    if (writing && !status) {
        if (_fseeki64(file, 0, 0) || fread(out->units, 1, 14, file) != (lr_size_t)out->position)
            status = 1;
    }
    lr_stream_forget(file);
    return native_close(file) || status;
}

static int native_case(void)
{
    for (int writing = 0; writing <= 1; ++writing) {
        struct observation system = {0}, adapted = {0};
        if (observe(1, writing, &system) || observe(0, writing, &adapted))
            return 31;
        if (system.result != adapted.result || system.error != adapted.error ||
            system.eof != adapted.eof || system.position != adapted.position)
            return 32;
        for (int i = 0; i < 10; ++i)
            if (system.units[i] != adapted.units[i])
                return 33;
    }
    return 0;
}

__declspec(noreturn) void __cdecl stdio_lines_entry(void)
{
    int bytes = narrow();
    int output = aliases();
    if (!output) output = output_case();
    int input = input_case();
    int native = native_case();
    if (bytes)
        puts("Longreach CRT narrow cursor failed");
    if (output)
        puts("Longreach CRT wide output failed");
    if (input)
        puts("Longreach CRT wide input failed");
    if (native)
        puts("Longreach CRT native wide line comparison failed");
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!bytes && !output && !input && !native && puts("Longreach CRT wide lines OK") < 0)
        exit(30);
    exit(bytes ? bytes : output ? output : input ? input : native);
}
