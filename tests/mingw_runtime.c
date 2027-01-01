// SPDX-License-Identifier: MIT
/* Real SDK startup and headers. Link only as a separate consumer. */
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <io.h>
#include <fcntl.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>
#include <time.h>
#include <longreach/gnu_abi.h>
#include <longreach/gnu_lconv.h>
#include <longreach/stream.h>
#include <longreach/h5.h>

static int roundtrip(FILE *file)
{
    const long long offset = 5368709137LL;
    fpos_t saved = 0;
    if (lr_stream_use_binary_position(file)) return 2;
    if (_fseeki64(file, offset, SEEK_SET) || fgetpos(file, &saved) ||
        saved != offset) return 3;
    if (fseek(file, 0, SEEK_SET) || _ftelli64(file) != 0 ||
        fsetpos(file, &saved) || _ftelli64(file) != offset) return 4;
    return 0;
}

static int narrow(FILE *file)
{
    char bytes[2];
    if (lr_stream_use_binary_position(file)) return 10;
    if (putc('A', file) != 'A' || _ftelli64(file) != 1) return 11;
    if (fwrite("BC", 1, 2, file) != 2 || _ftelli64(file) != 3) return 12;
    if (_fseeki64(file, 0, SEEK_SET) || _ftelli64(file)) return 13;
    if (getc(file) != 'A' || _ftelli64(file) != 1) return 14;
    if (fread(bytes, 1, 2, file) != 2 || _ftelli64(file) != 3 ||
        bytes[0] != 'B' || bytes[1] != 'C') return 15;
    return 0;
}

static int locales(void)
{
    char bytes[4];
    size_t written;
    mbstate_t state = {0};
    if (!setlocale(LC_NUMERIC, "Russian_Russia.1251")) return 20;
    struct lconv *values = localeconv();
    if (!values || !values->decimal_point || values->decimal_point[0] != ',' ||
        values->decimal_point[1]) return 21;
#ifdef LR_P3_LCONV
    if (!values->_W_decimal_point || values->_W_decimal_point[0] != L',' ||
        values->_W_decimal_point[1]) return 22;
#endif
    _locale_t loc = _create_locale(LC_ALL, "C");
    if (!loc) return 23;
    int classified = _iswctype_l(L'A', 1, loc) && !_iswctype_l(L'a', 1, loc);
    _free_locale(loc);
    if (!classified) return 24;
    if (!setlocale(LC_CTYPE, "Russian_Russia.1251") ||
        wcrtomb_s(&written, bytes, sizeof(bytes), 0x0410, &state) ||
        written != 1 || (unsigned char)bytes[0] != 0xc0) return 25;
    if (setlocale(LC_CTYPE, "Japanese_Japan.932")) {
        if (wcrtomb_s(&written, bytes, sizeof(bytes), 0x65e5, &state) ||
            written != 2 || (unsigned char)bytes[0] != 0x93 ||
            (unsigned char)bytes[1] != 0xfa) return 26;
    } else if (puts("SKIP native Japanese LC_CTYPE unavailable") < 0) {
        return 27;
    }
    return setlocale(LC_ALL, "C") ? 0 : 28;
}

static int check_file(const char *path, int transfer)
{
    // System tmpfile can require access to the root of the current drive.
    // Create an exclusive file in the caller's scratch directory instead.
    int fd = _open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_EXCL, _S_IREAD | _S_IWRITE);
    if (fd < 0) return 1;
    FILE *file = _fdopen(fd, "r+b");
    if (!file) {
        _close(fd);
        _unlink(path);
        return 2;
    }
    int status = transfer ? narrow(file) : roundtrip(file);
    if (fclose(file) && !status) status = 5;
    struct stat record;
    if (!status && (stat(path, &record) || record.st_size != (transfer ? 3 : 0))) status = 6;
    if (_unlink(path) && !status) status = 9;
    return status;
}

int main(void)
{
    int status = check_file("lr-joint.dat", 0);
    if (!status) status = check_file("lr-bytes.dat", 1);
    if (!status) status = locales();
    if (!status && (difftime(100, 0) != 100 || difftime(0, 100) != -100)) status = 7;
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT GNU joint client OK") < 0) return 8;
    return status;
}
