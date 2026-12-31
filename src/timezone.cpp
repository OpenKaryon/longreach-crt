// SPDX-License-Identifier: MIT
#include <longreach/timezone.h>
#include "import_private.h"
#include "parameter_private.h"
#include "zone_private.h"

extern "C" __declspec(dllimport) unsigned long __stdcall GetTimeZoneInformation(lr_zone *);
extern "C" __declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableW(
    const lr_wchar_t *, lr_wchar_t *, unsigned long);
#ifndef LR_CONSUMER_ZONE
extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(
    unsigned, unsigned long, const lr_wchar_t *, int, char *, int, const char *, int *);
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

enum { NAME_BYTES = 128 };
static char names[2][NAME_BYTES] = {"PST", "PDT"};
char *_tzname[2] = {names[0], names[1]};
long _timezone = 28800;
int _daylight = 1;
long _dstbias = -3600;

LR_BIND(_timezone);
LR_BIND(_tzname);
LR_BIND(_daylight);
LR_BIND(_dstbias);
/* Both spellings import the same storage, including the two-element array. */
LR_SLOT_LINKAGE long *const legacy_zone __asm__(LR_COFF_IMPORT "timezone") = &_timezone;
LR_SLOT_LINKAGE int *const legacy_daylight __asm__(LR_COFF_IMPORT "daylight") = &_daylight;
LR_SLOT_LINKAGE char *(*const legacy_names)[2] __asm__(LR_COFF_IMPORT "tzname") = &_tzname;

static lr_zone_rule active;
static unsigned char busy;
static int ready;

static void acquire(void)
{
    while (__atomic_test_and_set(&busy, __ATOMIC_ACQUIRE))
        Sleep(1);
}

static void release(void)
{
    __atomic_clear(&busy, __ATOMIC_RELEASE);
}

#endif

static int label(const lr_wchar_t **p, lr_wchar_t *out)
{
    for (unsigned i = 0; i < 3; ++i) {
        unsigned ch = **p;
        if ((ch < 'a' || ch > 'z') && (ch < 'A' || ch > 'Z'))
            return 0;
        out[i] = ch;
        ++*p;
    }
    out[3] = 0;
    return 1;
}

static int number(const lr_wchar_t **p)
{
    if (**p < '0' || **p > '9')
        return -1;
    int n = *(*p)++ - '0';
    if (**p >= '0' && **p <= '9')
        n = n * 10 + *(*p)++ - '0';
    return n;
}

static int parse(const lr_wchar_t *p, lr_zone_rule *rule)
{
    lr_zone *zone = &rule->win;
    if (!label(&p, zone->standard_name))
        return 0;
    // The system CRT accepts a bare three-letter label (e.g. UTC)
    // with zero bias. A sign, if present, still requires a number.
    if (!*p)
        return 1;
    int sign = *p == '-' ? -1 : 1;
    if (*p == '-' || *p == '+')
        ++p;
    int h = number(&p), m = 0, s = 0;
    if (*p == ':') {
        ++p;
        m = number(&p);
        if (*p == ':') {
            ++p;
            s = number(&p);
        }
    }
    if ((unsigned)h > 23 || (unsigned)m > 59 || (unsigned)s > 59)
        return 0;
    zone->bias = sign * (60 * h + m);
    rule->seconds = sign * s;
    if (*p) {
        // MSVCRT consumes the daylight label without interpreting a
        // following offset, longer name or POSIX transition suffix.
        if (!label(&p, zone->daylight_name))
            return 0;
        /* Recurring US rule since 2007, Sunday is weekday zero. */
        zone->daylight = lr_system_time{0, 3, 0, 2, 2, 0, 0, 0};
        zone->standard = lr_system_time{0, 11, 0, 1, 2, 0, 0, 0};
        zone->daylight_bias = -60;
    }
    return 1;
}

static void read_rule(lr_zone_rule *out)
{
    lr_wchar_t text[32];
    unsigned long count = GetEnvironmentVariableW(L"TZ", text, 32);
    *out = lr_zone_rule{};
    if (count && count < 32 && parse(text, out))
        return;
    out->seconds = 0;
    if (GetTimeZoneInformation(&out->win) == 0xffffffffUL) {
        *out = lr_zone_rule{};
        parse(L"PST8PDT", out);
    }
}

#ifdef LR_CONSUMER_ZONE
/* A host CRT owns its timezone variables. Take an independent Win32
   snapshot for each Longreach calendar operation in this profile. */
void lr_zone_snapshot(lr_zone_rule *out)
{
    read_rule(out);
}
#else
static void encode(char *dst, const lr_wchar_t *src)
{
    int n = 0;
    while (n < 32 && src[n])
        ++n;
    int written = n ? WideCharToMultiByte(0, 0, src, n, dst, NAME_BYTES - 1, 0, 0) : 0;
    dst[written] = 0;
}

static void refresh(void)
{
    read_rule(&active);
    const lr_zone *z = &active.win;
    _daylight = z->standard.month && z->daylight.month;
    long standard = _daylight ? z->standard_bias : 0;
    _timezone = (z->bias + standard) * 60 + active.seconds;
    _dstbias = _daylight ? (z->daylight_bias - standard) * 60 : 0;
    encode(names[0], z->standard_name);
    if (_daylight)
        encode(names[1], z->daylight_name);
    else
        names[1][0] = 0;
    ready = 1;
}

extern "C" void __cdecl _tzset(void)
{
    acquire();
    refresh();
    release();
}

extern "C" void __cdecl tzset(void)
{
    _tzset();
}

void lr_zone_snapshot(lr_zone_rule *out)
{
    acquire();
    if (!ready)
        refresh();
    *out = active;
    release();
}

extern "C" int __cdecl _get_daylight(int *out)
{
    if (!out)
        return lr_bad_argument(22);
    acquire();
    *out = _daylight;
    release();
    return 0;
}

extern "C" int __cdecl _get_timezone(long *out)
{
    if (!out)
        return lr_bad_argument(22);
    acquire();
    *out = _timezone;
    release();
    return 0;
}

extern "C" int __cdecl _get_dstbias(long *out)
{
    if (!out)
        return lr_bad_argument(22);
    acquire();
    *out = _dstbias;
    release();
    return 0;
}

extern "C" int __cdecl _get_tzname(lr_size_t *needed, char *out, lr_size_t size, int index)
{
    if (!needed || (unsigned)index > 1 || (!out != !size))
        return lr_bad_argument(22);
    acquire();
    const char *name = names[index];
    lr_size_t n = 1;
    while (name[n - 1])
        ++n;
    *needed = n;
    if (out && size < n) {
        out[0] = 0;
        release();
        *_errno() = 34;
        return 34;
    }
    if (out)
        for (lr_size_t i = 0; i < n; ++i)
            out[i] = name[i];
    release();
    return 0;
}

LR_BIND(_tzset);
LR_BIND(_get_daylight);
LR_BIND(_get_timezone);
LR_BIND(_get_dstbias);
LR_BIND(_get_tzname);
#endif
