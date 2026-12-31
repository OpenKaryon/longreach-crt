// SPDX-License-Identifier: MIT
extern "C" __declspec(dllimport) long long __cdecl _lseeki64(int, long long, int);

/* The GNU large-file ABI resolves lseek to this link name. Keep the
   ordinary 32-bit-offset function distinct and share the CRT descriptor. */
extern "C" long long __cdecl lseek64(int fd, long long offset, int origin)
{
    return _lseeki64(fd, offset, origin);
}
