// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/files.h>
#include <longreach/h5.h>
#include <longreach/stream.h>
#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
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
OS void __cdecl rewind(void *);
OS int __cdecl fflush(void *);
OS void __cdecl _lock_file(void *);
OS void __cdecl _unlock_file(void *);

typedef __INTPTR_TYPE__ search_handle;
search_handle __cdecl _findfirst32(const char *, struct lr_finddata32 *);
int __cdecl _findnext32(search_handle, struct lr_finddata32 *);
search_handle __cdecl _findfirst64(const char *, struct lr_finddata64 *);
int __cdecl _findnext64(search_handle, struct lr_finddata64 *);
search_handle __cdecl _wfindfirst64(const lr_wchar_t *, struct lr_wfinddata64 *);
int __cdecl _findclose(search_handle);

static const lr_wchar_t name[] = L"lr-binary-large.dat";
static const lr_wchar_t other[] = L"lr-binary-\u65e5\u672c.dat";

static int find_records(void)
{
    const long long length = 5368709125LL; /* 5 GiB + 5 */
    const unsigned long low = (unsigned long)length;
    struct lr_finddata32 small;
    struct lr_finddata64 full;
    struct lr_wfinddata64 wide;
    search_handle h = _findfirst32("lr-binary-large.dat", &small);
    if (h == -1) return 31;
    if (_findclose(h) || small.size != low) return 32;

    h = _findfirst32("lr-binary-*.dat", &small);
    if (h == -1) return 33;
    unsigned seen = 0;
    do {
        if (small.size == low) seen |= 1;
        if (!small.size) seen |= 2;
    } while (!_findnext32(h, &small));
    if (_findclose(h) || seen != 3) return 34;

    h = _findfirst64("lr-binary-*.dat", &full);
    if (h == -1) return 35;
    seen = 0;
    do {
        if (full.size == length) seen |= 1;
        if (!full.size && full.name[0]) seen |= 2;
    } while (!_findnext64(h, &full));
    if (_findclose(h) || seen != 3) return 36;

    h = _wfindfirst64(other, &wide);
    if (h == -1) return 37;
    if (_findclose(h)) return 38;
    for (unsigned i = 0; i < sizeof(other) / sizeof(*other); ++i)
        if (wide.name[i] != other[i]) return 39;
    return 0;
}

OS int __cdecl _fileno(void *);
#define DECLARE_STATUS(bits) \
    int __cdecl _stat##bits(const char *, struct lr_stat##bits *); \
    int __cdecl _wstat##bits(const lr_wchar_t *, struct lr_stat##bits *); \
    int __cdecl _fstat##bits(int, struct lr_stat##bits *)
DECLARE_STATUS(32);
DECLARE_STATUS(32i64);
#ifdef LR_P3_LCONV
/* MinGW 13 uses import slots for all three spellings. */
OS int __cdecl _stat64i32(const char *, struct lr_stat64i32 *);
OS int __cdecl _wstat64i32(const lr_wchar_t *, struct lr_stat64i32 *);
OS int __cdecl _fstat64i32(int, struct lr_stat64i32 *);
#else
DECLARE_STATUS(64i32);
#endif
DECLARE_STATUS(64);

static int check_status(void *file, long long bytes)
{
    int fd = _fileno(file);
    struct lr_stat64 ref;
    if (fd < 0 || _fstat64(fd, &ref) || ref.st_size != bytes ||
        ref.st_mtime <= 0 || ref.st_ctime <= 0)
        return 50;
    /* Descriptor and path drive numbers may differ. Compare common fields. */
#define MATCH(r) ((r).st_size == bytes && (r).st_mode == ref.st_mode && \
                  (r).st_atime == ref.st_atime && (r).st_mtime == ref.st_mtime && \
                  (r).st_ctime == ref.st_ctime)
#define CHECK_STATUS(bits, code) do { \
    struct lr_stat##bits record; \
    if (_stat##bits("lr-binary-large.dat", &record) || !MATCH(record)) return code; \
    if (_wstat##bits(name, &record) || !MATCH(record)) return code + 1; \
    if (_fstat##bits(fd, &record) || !MATCH(record)) return code + 2; \
} while (0)
    CHECK_STATUS(64, 51);
    CHECK_STATUS(32i64, 54);
    if (bytes <= 2147483647LL) {
        CHECK_STATUS(32, 57);
        CHECK_STATUS(64i32, 60);
    } else {
        // The signed 32-bit status view rejects overflow before publication.
        // The unsigned find record has a different low-DWORD contract.
        struct lr_stat64i32 record;
        unsigned char *bytes_out = (unsigned char *)&record;
        for (unsigned op = 0; op < 3; ++op) {
            for (unsigned i = 0; i < sizeof(record); ++i) bytes_out[i] = 0xa5;
            *_errno() = 0;
            int result = op == 0 ? _stat64i32("lr-binary-large.dat", &record) :
                         op == 1 ? _wstat64i32(name, &record) : _fstat64i32(fd, &record);
            if (result != -1 || *_errno() != 34) return 63 + (int)op;
            for (unsigned i = 0; i < sizeof(record); ++i)
                if (bytes_out[i] != 0xa5) return 66 + (int)op;
        }
    }
#undef CHECK_STATUS
#undef MATCH
    return 0;
}

static int exercise(void *file)
{
    const long long offsets[] = {2147483646LL, 2147483647LL, 2147483659LL,
                                 4294967333LL, 5368709124LL};
    if (lr_stream_use_binary_position(file)) return 1;
    if (fputc('S', file) != 'S' || fflush(file)) return 8;
    rewind(file);
    if (ungetc('X', file) != 'X' || fgetc(file) != 'X' || _ftelli64(file) != 0 ||
        fgetc(file) != 'S' || _ftelli64(file) != 1) return 9;
    rewind(file);
    if (ungetc('Y', file) != 'Y') return 10;
    rewind(file);
    if (fgetc(file) != 'S' || _ftelli64(file) != 1) return 11;
    int small = check_status(file, 1);
    if (small) return small;
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(*offsets); ++i) {
        if (_fseeki64(file, offsets[i], 0)) return 2;
        long long cookie;
        if (fgetpos(file, &cookie) || cookie != offsets[i]) return 3;
        _lock_file(file);
        int written = fputc('A' + (int)i, file);
        long long position = _ftelli64(file);
        _unlock_file(file);
        if (written != 'A' + (int)i || position != offsets[i] + 1 || fflush(file)) return 4;
        int status = check_status(file, position);
        if (status) return status;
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
    /* Reopen the empty sparse seed without retruncating it. */
    void *file = native_open("lr-binary-large.dat", "r+b");
    int status = file ? exercise(file) : 22;
    if (file) {
        lr_stream_forget(file);
        if (native_close(file) && !status) status = 23;
    }
    if (!status) {
        void *second = CreateFileW(other, 0xc0000000UL, 0, 0, 1, 0x80, 0);
        if (second == (void *)-1) status = 30;
        else {
            status = CloseHandle(second) ? find_records() : 40;
            if (!DeleteFileW(other) && !status) status = 41;
        }
    }
    lr_thread_shutdown();
    lr_stdio_shutdown();
    if (!DeleteFileW(name) && !status) status = 24;
    if (!status && puts("Longreach CRT large binary FILE OK") < 0) status = 25;
    exit(status);
}
