// SPDX-License-Identifier: MIT
#include <longreach/calendar.h>
#include <longreach/h5.h>
#include <longreach/locale.h>
#include <longreach/stream.h>

#define OS __declspec(dllimport)
OS __declspec(noreturn) void __cdecl exit(int);
OS int __cdecl puts(const char *);
OS int *__cdecl _errno(void);
OS void *__cdecl malloc(lr_size_t);
OS void __cdecl free(void *);
OS void *__cdecl _aligned_malloc(lr_size_t, lr_size_t);
OS void __cdecl _aligned_free(void *);
OS void *__cdecl tmpfile(void);
OS int __cdecl native_close(void *);
OS int __cdecl fprintf(void *, const char *, ...);
OS int __cdecl fflush(void *);
OS lr_size_t __cdecl fread(void *, lr_size_t, lr_size_t, void *);
OS int __cdecl fseeko64(void *, long long, int);
OS long long __cdecl _ftelli64(void *);
OS int __cdecl _gmtime64_s(struct lr_tm *, const lr_time64_t *);
OS double __cdecl _difftime32(lr_time32_t, lr_time32_t);
OS double __cdecl _difftime64(lr_time64_t, lr_time64_t);
OS struct lr_tm *__cdecl _gmtime64(const lr_time64_t *);
OS void __cdecl _lock_file(void *);
OS void __cdecl _unlock_file(void *);

/* Direct C calls also cover static table construction and numeric argument
   widths independently of the compiler used for the implementation. */
const unsigned short *__cdecl lr_ctype_table(void);

_Static_assert(sizeof(void *) * 8 == EXPECT_BITS, "client pointer width");
_Static_assert(sizeof(long double) == EXPECT_LDBL && __LDBL_MANT_DIG__ == 64,
               "GNU extended precision");

static int conversions(lr_locale_t locale)
{
    const unsigned short *table = lr_ctype_table();
    for (int c = 0; c < 256; ++c)
        if (table[c] != _isctype_l(c, 0x1ff, locale))
            return 12;

    signed char small;
    unsigned short medium;
    long signed_long;
    unsigned long long large;
    int used;
    if (_sscanf_l("-5 400 12345 6000000000", "%hhd %hu %ld %I64u%n", locale,
                  &small, &medium, &signed_long, &large, &used) != 4 ||
        small != -5 || medium != 400 || signed_long != 12345 ||
        large != 6000000000ULL || used != 23)
        return 13;

    float single;
    double normal;
    long double extended;
    if (_sscanf_l("1.5 2.25 3.125", "%f %lf %Lf", locale, &single, &normal, &extended) != 3 ||
        single != 1.5f || normal != 2.25 || extended != 3.125L)
        return 14;

    // Match the system decimal scanner's cursor, including bounded
    // input. A complete exponent must still change the value.
    char tail;
    if (_sscanf_l("1e+", "%lf%n", locale, &normal, &used) != 1 ||
        normal != 1 || used != 3 ||
        _sscanf_l("1e", "%f%n", locale, &single, &used) != 1 ||
        single != 1 || used != 2 ||
        _sscanf_l("1E-x", "%Lf%n%c", locale, &extended, &used, &tail) != 2 ||
        extended != 1 || used != 3 || tail != 'x' ||
        _sscanf_l("1e+2", "%3lf%n%c", locale, &normal, &used, &tail) != 2 ||
        normal != 1 || used != 3 || tail != '2' ||
        _sscanf_l("1e+2", "%lf%n", locale, &normal, &used) != 1 ||
        normal != 100 || used != 4)
        return 18;
    char *end;
    const char *input = "1e+";
    if (_strtod_l(input, &end, locale) != 1 || end != input + 1 ||
        _sscanf_l("0x1p-", "%lf%n", locale, &normal, &used) != 1 ||
        normal != 1 || used != 3)
        return 19;

    /* One plus 2^-60 survives x87, but not a binary64 intermediate.
       Inspect only the payload, never the ABI-specific trailing padding. */
    static const unsigned char expected[10] = {8, 0, 0, 0, 0, 0, 0, 0x80, 0xff, 0x3f};
    if (_sscanf_l("0x1.000000000000001p+0", "%Lf", locale, &extended) != 1 ||
        extended != 0x1.000000000000001p+0L)
        return 16;
    for (unsigned i = 0; i < sizeof(expected); ++i)
        if (((const unsigned char *)&extended)[i] != expected[i])
            return 17;

    /* Width-limited numeric fields use both inline and allocated storage. */
    char digits[105];
    for (unsigned i = 0; i < 101; ++i)
        digits[i] = '0';
    digits[101] = '7';
    digits[102] = '4';
    digits[103] = '2';
    digits[104] = 0;
    int first, second;
    if (_sscanf_l(digits, "%102d%2d", locale, &first, &second) != 2 ||
        first != 7 || second != 42)
        return 15;
    return 0;
}

/* The public narrow entry uses the same engine as the private wide path. */
int lr_vscan(const void *, const void *, int, lr_locale_t, __builtin_va_list);

static int wide_scan(const lr_wchar_t *format, lr_locale_t locale, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, locale);
    int assigned = lr_vscan(L"\U0001F600!", format, 1, locale, args);
    __builtin_va_end(args);
    return assigned;
}

static int scan_encoding(lr_locale_t utf)
{
    const char *bad[] = {"\xc0!", "A\xc0!", "A\xe2\x82"};
    lr_wchar_t out[4] = {0};
    int used = -1;
    for (unsigned i = 0; i < sizeof(bad) / sizeof(*bad); ++i) {
        *_errno() = 0;
        if (_sscanf_l(bad[i], "%2ls%n", utf, out, &used) != -1 ||
            *_errno() != 42 || used != -1) return 43;
    }
    int first = 0;
    *_errno() = 0;
    if (_sscanf_l("7 A\xc0!", "%d %2ls%n", utf, &first, out, &used) != 1 ||
        *_errno() != 42 || first != 7 || used != -1) return 44;
    *_errno() = 0;
    if (_sscanf_l("A B", "%2ls%n", utf, out, &used) != 1 || used != 1 ||
        out[0] != 'A' || out[1] || *_errno()) return 45;
    if (_sscanf_l("A\xf0\x9f\x98\x80", "%2ls%n", utf, out, &used) != 1 ||
        used != 1 || out[0] != 'A' || out[1] || *_errno()) return 46;
    return 0;
}

static int scalar_sets(lr_locale_t utf)
{
    lr_wchar_t out[3] = {0};
    int used = -1;
    if (_sscanf_l("\xf0\x9f\x98\x80!", "%2l[\xf0\x9f\x98\x80]%n", utf, out, &used) != 1 ||
        used != 4 || out[0] != 0xd83d || out[1] != 0xde00 || out[2]) return 39;
    char bytes[9] = {0};
    if (wide_scan(L"%2h[\U0001F600]%n", utf, bytes, &used) != 1 || used != 2 ||
        (unsigned char)bytes[0] != 0xf0 || (unsigned char)bytes[1] != 0x9f ||
        (unsigned char)bytes[2] != 0x98 || (unsigned char)bytes[3] != 0x80 || bytes[4] ||
        wide_scan(L"%2h[^\U0001F600]", utf, bytes) != 0 ||
        wide_scan(L"%2h[\U0001F601-\U0001F5FF]", utf, bytes) != 1 ||
        wide_scan(L"%1h[\U0001F600]", utf, bytes) != 0) return 40;
    lr_locale_t jp = _create_locale(LR_LC_ALL, "ja-JP.932");
    if (!jp) return 41;
    int count = _sscanf_l("\x81\x5d!", "%1l[\x81\x5d]%n", jp, out, &used);
    int bytes_used = -1;
    // The native narrow set is byte-oriented. Its first ']' closes
    // the set and the following literal ']' consumes the trail byte.
    int narrow = _sscanf_l("\x81\x5d!", "%2[\x81\x5d]%n", jp, bytes, &bytes_used);
    _free_locale(jp);
    if (count != 1 || used != 2 || out[0] != 0x2010 || out[1]) return 42;
    if (narrow != 1 || bytes_used != 2 || (unsigned char)bytes[0] != 0x81 || bytes[1]) return 47;
    return scan_encoding(utf);
}

static int sets(lr_locale_t basic)
{
    char word[4] = {0};
    lr_wchar_t wide[5] = {0};
    int used = -1;
    if (_sscanf_l("abc!", "%3[z-a]", basic, word) != 1 ||
        word[0] != 'a' || word[1] != 'b' || word[2] != 'c' || word[3])
        return 30;
    if (_sscanf_l("abc!", "%3[^z-a]", basic, word) != 0 ||
        _sscanf_l("!-a", "%3[^z-a]", basic, word) != 1 ||
        word[0] != '!' || word[1] != '-' || word[2])
        return 31;
    if (_sscanf_l("abc!", "%3l[a-c]%n", basic, wide, &used) != 1 || used != 3 ||
        wide[0] != 'a' || wide[1] != 'b' || wide[2] != 'c' || wide[3])
        return 32;
    if (_sscanf_l("abcx", "%l[^x]", basic, wide) != 1 || wide[2] != 'c' || wide[3])
        return 33;
    if (_sscanf_l("]-!", "%3l[]-]", basic, wide) != 1 ||
        wide[0] != ']' || wide[1] != '-' || wide[2])
        return 34;
    lr_locale_t ru = _create_locale(LR_LC_ALL, "ru-RU.1251");
    if (!ru) return 35;
    int count = _sscanf_l("\xc0\xc1!", "%3l[\xdf-\xc0]%n", ru, wide, &used);
    _free_locale(ru);
    if (count != 1 || used != 2 || wide[0] != 0x410 || wide[1] != 0x411 || wide[2])
        return 36;
    lr_locale_t utf = _create_locale(LR_LC_ALL, "ru-RU.UTF-8");
    if (!utf) return 37;
    count = _sscanf_l("\xd0\x90\xd0\x91!", "%1l[\xd0\x90-\xd0\xaf]%n", utf, wide, &used);
    int result = scalar_sets(utf);
    _free_locale(utf);
    if (count != 1 || used != 2 || wide[0] != 0x410 || wide[1])
        return 38;
    return result;
}

static int positive(void)
{
    void *p = malloc(16);
    void *q = _aligned_malloc(32, 16);
    if (!p || !q || ((__UINTPTR_TYPE__)q & 15))
        return 1;
    free(p);
    _aligned_free(q);
    lr_locale_t locale = _create_locale(LR_LC_ALL, "C");
    if (!locale)
        return 2;
    char *end;
    double value = _strtod_l("25.75", &end, locale);
    void *pointer = 0;
    int number = 0;
    int scanned = _sscanf_l("42 0x20", "%d %p", locale, &number, &pointer);
    int result = conversions(locale);
    if (!result) result = sets(locale);
    _free_locale(locale);
    if (result)
        return result;
    if (value != 25.75 || *end || scanned != 2 || number != 42 || pointer != (void *)32)
        return 3;
    const lr_time64_t seconds = 946684800;
    if (_difftime32(100, 0) != 100 || _difftime32(0, 100) != -100 ||
        _difftime64(100, 0) != 100 || _difftime64(0, 100) != -100 ||
        _difftime32(0, 0) != 0 || _difftime64(0, 0) != 0 ||
        _difftime64(9007199254740993LL, 9007199254740992LL) != 1)
        return 11;
    struct lr_tm calendar;
    if (_gmtime64_s(&calendar, &seconds) || calendar.tm_year != 100 || calendar.tm_mon ||
        calendar.tm_mday != 1 || calendar.tm_wday != 6 || !_gmtime64(&seconds))
        return 4;
    if (_configthreadlocale(_ENABLE_PER_THREAD_LOCALE) != _DISABLE_PER_THREAD_LOCALE ||
        !lr_set_ctype("ru-RU.UTF-8"))
        return 5;
    lr_thread_detach();
    if (_configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE)
        return 6;
    void *file = tmpfile();
    if (!file || lr_stream_use_native_position(file))
        return 7;
    _lock_file(file);
    _unlock_file(file);
    if (fprintf(file, "%d", 42) != 2 || fflush(file) || _ftelli64(file) != 2 || fseeko64(file, 0, 0))
        return 8;
    char bytes[3];
    if (fread(bytes, 1, sizeof(bytes), file) != 2 || bytes[0] != '4' || bytes[1] != '2')
        return 9;
    lr_stream_forget(file);
    return native_close(file) ? 10 : 0;
}

__declspec(noreturn) void __cdecl positive_entry(void)
{
    int status = positive();
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT positive checks OK") < 0)
        status = 11;
    exit(status);
}
