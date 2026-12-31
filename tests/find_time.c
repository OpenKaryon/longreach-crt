// SPDX-License-Identifier: MIT
#include <longreach/files.h>
#include <longreach/locale.h>
#include <longreach/errors.h>
#include <longreach/h5.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
OS unsigned __stdcall GetACP(void);
OS unsigned __stdcall GetOEMCP(void);
OS int __stdcall WriteFile(void *, const void *, unsigned long, unsigned long *, void *);
OS void *__cdecl native_open(const char *, const char *);
OS int __cdecl native_get(void *);
OS void *__cdecl native_wopen(const lr_wchar_t *, const lr_wchar_t *);
OS int __cdecl native_error(void *);
OS int __cdecl native_eof(void *);
OS int __cdecl native_snprintf(char *, lr_size_t, const char *, ...);
OS int __stdcall AreFileApisANSI(void);
OS int __cdecl native_close(void *);
OS int __cdecl _open(const char *, int, ...);
OS int __cdecl _read(int, void *, unsigned);
OS int __cdecl _close(int);
OS void __stdcall SetFileApisToOEM(void);
OS void __stdcall SetFileApisToANSI(void);
OS int __stdcall MultiByteToWideChar(unsigned, unsigned long, const char *, int, lr_wchar_t *, int);
OS int __stdcall WideCharToMultiByte(unsigned, unsigned long, const lr_wchar_t *, int,
                                      char *, int, const char *, int *);
OS void *__stdcall CreateFileW(const lr_wchar_t *, unsigned long, unsigned long, void *,
                               unsigned long, unsigned long, void *);
OS int __stdcall CloseHandle(void *);
OS int __stdcall DeleteFileW(const lr_wchar_t *);
int __cdecl _stat64(const char *, struct lr_stat64 *);
int __cdecl _wstat64(const lr_wchar_t *, struct lr_stat64 *);
int __cdecl _utime64(const char *, struct lr_utimbuf64 *);
OS int __cdecl _wutime64(const lr_wchar_t *, struct lr_utimbuf64 *);
typedef __INTPTR_TYPE__ search_handle;
int __cdecl _findclose(search_handle);
OS search_handle __cdecl native_first64(const char *, struct lr_finddata64 *);
int path_errors(void);
int date_status(const char *, const lr_wchar_t *, lr_time64_t);

static const lr_wchar_t *const names[] = {L"lr-ts-a.dat", L"lr-ts-b.dat", L"lr-ts-c.dat"};
static const lr_time64_t stamps[] = {946684800, 2208988800LL, 2147483647};

#define SEARCH(label, first, next, record, unit, pattern, single) \
search_handle __cdecl first(const unit *, struct record *); \
int __cdecl next(search_handle, struct record *); \
static int label(void) \
{ \
    struct record entry; \
    const lr_time64_t future = sizeof(entry.time_write) == 4 ? -1 : stamps[1]; \
    search_handle h = first(single, &entry); \
    if (h == -1) return 1; \
    if (_findclose(h) || entry.time_write != future || entry.time_access != stamps[0]) return 2; \
    h = first(pattern, &entry); \
    if (h == -1) return 3; \
    unsigned seen = 0; \
    do { \
        unsigned i = (unsigned)entry.name[6] - 'a'; \
        if (i > 2 || (seen & (1U << i)) || \
            entry.time_write != (i == 1 ? future : stamps[i])) { \
            _findclose(h); \
            return 4; \
        } \
        seen |= 1U << i; \
    } while (!next(h, &entry)); \
    if (*_errno() != 2) { _findclose(h); return 6; } \
    return _findclose(h) || seen != 7 ? 5 : 0; \
}

SEARCH(small, _findfirst32, _findnext32, lr_finddata32, char, "lr-ts-?.dat", "lr-ts-b.dat")
SEARCH(large, _findfirst32i64, _findnext32i64, lr_finddata32i64, char, "lr-ts-?.dat", "lr-ts-b.dat")
SEARCH(wsmall, _wfindfirst32, _wfindnext32, lr_wfinddata32, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")
SEARCH(wlarge, _wfindfirst32i64, _wfindnext32i64, lr_wfinddata32i64, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")
SEARCH(full, _findfirst64, _findnext64, lr_finddata64, char, "lr-ts-?.dat", "lr-ts-b.dat")

SEARCH(wfull, _wfindfirst64, _wfindnext64, lr_wfinddata64, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")
SEARCH(mixed, _findfirst64i32, _findnext64i32, lr_finddata64i32, char, "lr-ts-?.dat", "lr-ts-b.dat")
SEARCH(wmixed, _wfindfirst64i32, _wfindnext64i32, lr_wfinddata64i32, lr_wchar_t, L"lr-ts-?.dat", L"lr-ts-b.dat")

#ifdef __i386__
OS search_handle __cdecl _findfirst(const char *, struct lr_finddata32 *);
OS int __cdecl _findnext(search_handle, struct lr_finddata32 *);
static int legacy(void)
{
    struct lr_finddata32 entry;
    search_handle h = _findfirst("lr-ts-?.dat", &entry);
    if (h == -1) return 80;
    unsigned count = 0;
    do {
        if (entry.name[6] == 'b' && entry.time_write != -1) {
            _findclose(h);
            return 81;
        }
        ++count;
    } while (!_findnext(h, &entry));
    return _findclose(h) || count != 3 ? 82 : 0;
}
#endif

static const lr_wchar_t *const paths[] = {L"lr-cp-a.dat", L"lr-cp-b\u65e5.dat", L"lr-cp-c.dat"};

struct observation {
    int byte, error, eof, close, read_errno;
    int fd_byte, count, fd_close;
};

static void observe(const char *path, struct observation *out)
{
    void *file = native_open(path, "rb");
    out->byte = out->error = out->eof = out->close = -1;
    if (file) {
        *_errno() = 0;
        out->byte = native_get(file);
    }
    out->read_errno = *_errno();
    if (file) {
        out->error = native_error(file);
        out->eof = native_eof(file);
        out->close = native_close(file);
    }
    // Always collect the descriptor result, even if the stream failed.
    int fd = _open(path, 0x8000);
    unsigned char value = 0;
    out->count = fd < 0 ? -1 : _read(fd, &value, 1);
    out->fd_byte = value;
    out->fd_close = fd < 0 ? -1 : _close(fd);
}

static void report(const char *label, const struct observation *obs)
{
    char line[256];
    if (native_snprintf(line, sizeof(line),
        "%s fgetc=%d errno=%d ferror=%d feof=%d fclose=%d read=%d byte=%d close=%d",
        label, obs->byte, obs->read_errno, obs->error, obs->eof, obs->close,
        obs->count, obs->fd_byte, obs->fd_close) > 0) puts(line);
}

static int check_observation(const struct observation *obs, int expected)
{
    if (obs->error < 0) return 202;
    if (obs->error || obs->eof || obs->byte < 0) return 221;
    if (obs->close) return 222;
    if (obs->byte != expected) return 203;
    if (obs->fd_close < 0) return 204;
    if (obs->fd_close || obs->count != 1 || obs->fd_byte != expected) return 205;
    return 0;
}

static int reopen(int expected, const lr_wchar_t *wide)
{
    static const char pattern[] = "lr-pair-\x80.dat";
    struct observation original, returned;
    observe(pattern, &original);
    struct lr_finddata64 entry;
    struct lr_stat64 info;
    search_handle h = _findfirst64(pattern, &entry);
    if (h == -1 || _findclose(h) || entry.size != expected ||
        _stat64(entry.name, &info) || info.st_size != expected) return 201;
    for (unsigned i = 0; i < sizeof(pattern); ++i)
        if (entry.name[i] != pattern[i]) return 223;
    observe(entry.name, &returned);
    void *file = native_wopen(wide, L"rb");
    int unit = file ? native_get(file) : -1;
    int closed = file ? native_close(file) : -1;
    int wanted = 'A' + expected - 1;
    // LR uses the process file page. Verify it by exact wide identity.
    // Some system CRTs still use ACP in OEM mode even on the literal.
    // Both narrow APIs must agree before and after the LR lookup.
    int status = (closed || unit != wanted || !!AreFileApisANSI() != (expected == 2)) ? 224 : 0;
    int native = expected == 1 && original.byte == 'B' ? 'B' : wanted;
    if (!status) status = check_observation(&original, native);
    if (!status) status = check_observation(&returned, native);
    if (!status && expected == 1 &&
        puts(native == 'A' ? "OEM control: native fopen/_open selected OEM" :
                             "OEM control: native fopen/_open selected ANSI") < 0)
        status = 225;
    if (status) {
        char line[192];
        if (native_snprintf(line, sizeof(line),
            "ACP=%u OEMCP=%u ANSI=%d name=%02x size=%d wanted=%d wide=%d fclose=%d",
            GetACP(), GetOEMCP(), AreFileApisANSI(), (unsigned char)entry.name[8],
            expected, wanted, unit, closed) > 0) puts(line);
        report("literal", &original);
        report("returned", &returned);
    }
    return status;
}

static int update_pair(lr_wchar_t paths[2][16], int index, lr_time64_t stamp)
{
    static const char pattern[] = "lr-pair-\x80.dat";
    struct lr_stat64 selected, other, updated;
    struct lr_utimbuf64 times = {stamp, stamp};
    if (_wstat64(paths[1 - index], &other) || _stat64(pattern, &selected) ||
        selected.st_size != index + 1) return 240;
    if (_utime64(pattern, &times) || _stat64(pattern, &selected) ||
        selected.st_mtime != stamp || _wstat64(paths[index], &updated) ||
        updated.st_mtime != stamp) return 241;
    if (_wstat64(paths[1 - index], &updated) || updated.st_mtime != other.st_mtime)
        return 242;
    return 0;
}

// Two distinct names have the same byte spelling in different modes.
// The three target guest configurations use 1251/866 or 1252/437.
static int path_pair(void)
{
    static lr_wchar_t names[2][16] = {L"lr-pair-x.dat", L"lr-pair-x.dat"};
    unsigned cp = GetACP(), oem = GetOEMCP();
    if (!((cp == 1251 && oem == 866) || (cp == 1252 && oem == 437))) return 0;
    int count = 0, status = 0;
    for (int i = 0; i < 2; ++i) {
        if (!MultiByteToWideChar(i ? cp : oem, 8, "\x80", 1, &names[i][8], 1)) {
            status = 206;
            break;
        }
        void *file = CreateFileW(names[i], 0x40000000UL, 0, 0, 1, 0x80, 0);
        if (file == (void *)-1) { status = 207; break; }
        ++count;
        unsigned long n;
        int ok = WriteFile(file, i ? "BB" : "A", i + 1, &n, 0);
        if (!CloseHandle(file) || !ok || n != (unsigned)i + 1) { status = 208; break; }
    }
    if (!status && !lr_set_ctype("C")) status = 209;
    if (!status) status = reopen(2, names[1]);
    if (!status) status = update_pair(names, 1, 946684900);
    if (!status) {
        SetFileApisToOEM();
        status = reopen(1, names[0]);
        if (!status) status = update_pair(names, 0, 946684902);
        if (!status && !lr_set_ctype(cp == 1251 ? "ru-RU.1251" : "en-US.1252"))
            status = 243;
        if (!status) status = update_pair(names, 1, 946684904);
        SetFileApisToANSI();
        if (!lr_set_ctype("C") && !status) status = 244;
    }
    while (count)
        if (!DeleteFileW(names[--count]) && !status) status = 210;
    return status;
}

// This single-threaded test owns the process-wide file API mode.
// Pick an exact ACP name whose first non-ASCII byte would be read
// differently by the OEM APIs on the supported guest installations.
static int oem_mode(void)
{
    static lr_wchar_t path[] = L"lr-mode-x.dat";
    char pattern[40];
    unsigned cp = GetACP();
    // Explicit LR pages must stay fixed even when they happen to equal ACP.
    if (!lr_set_ctype(cp == 1251 ? "ru-RU.1251" : cp == 1252 ? "en-US.1252" : "en-US.UTF-8"))
        return 190;
    if (cp == 1251 || cp == 1252) {
        if (!MultiByteToWideChar(cp, 8, "\x80", 1, &path[8], 1)) return 191;
    } else {
        cp = 65001;
        path[8] = 0x00e9;
    }
    int length = WideCharToMultiByte(cp, 0, path, -1, pattern, sizeof(pattern), 0, 0);
    if (!length) return 192;
    void *file = CreateFileW(path, 0x40000000UL, 0, 0, 1, 0x80, 0);
    if (file == (void *)-1 || !CloseHandle(file)) return 193;
    SetFileApisToOEM();
    struct lr_finddata64 entry;
    search_handle h = _findfirst64(pattern, &entry);
    int status = h == -1 || _findclose(h) ? 194 : 0;
    for (int i = 0; !status && i < length; ++i)
        if (pattern[i] != entry.name[i]) status = 195;
    SetFileApisToANSI();
    if (!DeleteFileW(path)) return 196;
    return status;
}

static int non_acp(void)
{
    unsigned cp = GetACP() == 1251 ? 1252 : 1251;
    if (!lr_set_ctype(cp == 1251 ? "ru-RU.1251" : "en-US.1252")) return 90;
    char expected[260];
    int substituted = 0;
    int n = WideCharToMultiByte(cp, 0x400, paths[1], -1, expected, 260, 0, &substituted);
    if (!n || !substituted) return 91;

    struct lr_finddata64 item;
    search_handle h = _findfirst64("lr-cp-b*.dat", &item);
    if (h == -1) return 92;
    if (_findclose(h)) return 93;
    for (int j = 0; j < n; ++j)
        if (item.name[j] != expected[j]) return 94;

    h = _findfirst64("lr-cp-*.dat", &item);
    if (h == -1) return 95;
    unsigned mask = 0;
    do {
        unsigned i = (unsigned)item.name[6] - 'a';
        if (i > 2 || (mask & (1U << i))) { _findclose(h); return 96; }
        mask |= 1U << i;
    } while (!_findnext64(h, &item));
    int end = *_errno();
    if (_findclose(h) || mask != 7 || end != 2) return 97;
    struct lr_wfinddata64 wide;
    h = _wfindfirst64(L"lr-cp-b*.dat", &wide);
    if (h == -1 || _findclose(h)) return 98;
    for (unsigned j = 0; ; ++j) {
        if (wide.name[j] != paths[1][j]) return 99;
        if (!wide.name[j]) return 0;
    }
}

__declspec(noreturn) void __cdecl find_time_entry(void)
{
    int status = path_errors();
    struct lr_finddata64 missing;
    unsigned long dos = 0;
    if (!status && (_set_doserrno(999) || _findfirst64("lr-missing.dat", &missing) != -1 ||
                    *_errno() != 2 || _get_doserrno(&dos) || dos != 999)) status = 103;
    // XP and newer hosts can report different OS errors for the same
    // pattern. Use this system's CRT as the control for the narrow call.
    char pattern[300];
    for (unsigned i = 0; i < sizeof(pattern) - 1; ++i) pattern[i] = 'a';
    pattern[sizeof(pattern) - 1] = 0;
    if (!status) {
        *_errno() = 0;
        if (native_first64(pattern, &missing) != -1) status = 104;
        int expected = *_errno();
        *_errno() = 0;
        if (!status && (!expected || _findfirst64(pattern, &missing) != -1 ||
                        *_errno() != expected)) status = 105;
    }
    unsigned created = 0;
    for (unsigned i = 0; !status && i < 3; ++i) {
        void *file = CreateFileW(names[i], 0x40000000UL, 0, 0, 1, 0x80, 0);
        if (file == (void *)-1) { status = 70; break; }
        ++created;
        struct lr_utimbuf64 times = {stamps[0], stamps[i]};
        if (!CloseHandle(file) || _wutime64(names[i], &times)) status = 71;
    }
    if (!status) status = date_status("lr-ts-b.dat", names[1], stamps[1]);
    if (!status) status = date_status("lr-ts-c.dat", names[2], stamps[2]);
    int (*const cases[])(void) = {small, large, wsmall, wlarge, full, wfull, mixed, wmixed};
    for (unsigned i = 0; !status && i < sizeof(cases) / sizeof(*cases); ++i) {
        int failure = cases[i]();
        if (failure) status = 110 + (int)i * 10 + failure;
    }
#ifdef __i386__
    if (!status) status = legacy();
#endif
    while (created)
        if (!DeleteFileW(names[--created]) && !status) status = 72;
    for (unsigned i = 0; !status && i < 3; ++i) {
        void *file = CreateFileW(paths[i], 0x40000000UL, 0, 0, 1, 0x80, 0);
        if (file == (void *)-1) { status = 83; break; }
        ++created;
        if (!CloseHandle(file)) status = 84;
    }
    if (!status) status = path_pair();
    if (!status) status = oem_mode();
    if (!status) status = non_acp();
    while (created)
        if (!DeleteFileW(paths[--created]) && !status) status = 85;
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT directory times OK") < 0) status = 73;
    exit(status);
}
