// SPDX-License-Identifier: MIT
/* Real SDK startup and headers. Link only as a separate consumer. */
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <io.h>
#include <fcntl.h>
#include <locale.h>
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

int main(void)
{
    // System tmpfile can require access to the root of the current drive.
    // Create an exclusive file in the caller's scratch directory instead.
    const char *path = "lr-joint.dat";
    int fd = _open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_EXCL, _S_IREAD | _S_IWRITE);
    if (fd < 0) return 1;
    FILE *file = _fdopen(fd, "r+b");
    if (!file) {
        _close(fd);
        _unlink(path);
        return 2;
    }
    int status = roundtrip(file);
    if (fclose(file) && !status) status = 5;
    struct stat record;
    if (!status && (stat(path, &record) || record.st_size != 0)) status = 6;
    if (_unlink(path) && !status) status = 9;
    if (!status && (difftime(100, 0) != 100 || difftime(0, 100) != -100)) status = 7;
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
    if (!status && puts("Longreach CRT GNU joint client OK") < 0) return 8;
    return status;
}
