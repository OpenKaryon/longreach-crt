// SPDX-License-Identifier: MIT
#ifndef LONGREACH_LOCALE_H
#define LONGREACH_LOCALE_H
#include <longreach/base.h>

#ifdef __cplusplus
extern "C" {
#endif

#define _ENABLE_PER_THREAD_LOCALE 1
#define _DISABLE_PER_THREAD_LOCALE 2

enum { LR_LC_ALL = 0, LR_LC_COLLATE = 1, LR_LC_CTYPE = 2,
       LR_LC_MONETARY = 3, LR_LC_NUMERIC = 4, LR_LC_TIME = 5 };
/* Query with NULL. Named settings affect only Longreach character operations. */
const char *__cdecl lr_set_ctype(const char *name);

/* CTYPE1-compatible character properties. */
enum {
    LR_UPPER = 1, LR_LOWER = 2, LR_DIGIT = 4, LR_SPACE = 8, LR_PUNCT = 16,
    LR_CONTROL = 32, LR_BLANK = 64, LR_HEX = 128, LR_ALPHA = 0x103
};
typedef unsigned short lr_wint_t;
typedef struct lr_locale *lr_locale_t;
#ifdef LR_LOCALE_CONTROL_INDIRECT
#define LR_CONTROL_API __declspec(dllimport)
#else
#define LR_CONTROL_API
#endif
LR_CONTROL_API lr_locale_t __cdecl _create_locale(int category, const char *name);
LR_CONTROL_API lr_locale_t __cdecl _get_current_locale(void);
LR_CONTROL_API void __cdecl _free_locale(lr_locale_t locale);
LR_CONTROL_API int __cdecl _configthreadlocale(int mode);
#undef LR_CONTROL_API
lr_locale_t __cdecl _wcreate_locale(int category, const lr_wchar_t *name);

#ifdef LR_LOCALE_INDIRECT
#define LR_LOCALE_API __declspec(dllimport)
#else
#define LR_LOCALE_API
#endif

LR_LOCALE_API int __cdecl _tolower_l(int c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _toupper_l(int c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _isctype_l(int c, int mask, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswalpha_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswcntrl_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswdigit_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswlower_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswprint_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswpunct_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswspace_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswupper_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _iswxdigit_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API lr_wint_t __cdecl _towlower_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API lr_wint_t __cdecl _towupper_l(lr_wint_t c, lr_locale_t locale);
LR_LOCALE_API int __cdecl _mbtowc_l(lr_wchar_t *out, const char *src, lr_size_t count, lr_locale_t locale);
#ifdef LR_COLLATE_INDIRECT
#define LR_COLLATE_API __declspec(dllimport)
#else
#define LR_COLLATE_API
#endif
LR_COLLATE_API int __cdecl strcoll(const char *a, const char *b);
LR_COLLATE_API int __cdecl wcscoll(const lr_wchar_t *a, const lr_wchar_t *b);
LR_COLLATE_API lr_size_t __cdecl strxfrm(char *dst, const char *src, lr_size_t count);
LR_COLLATE_API lr_size_t __cdecl wcsxfrm(lr_wchar_t *dst, const lr_wchar_t *src, lr_size_t count);
#undef LR_COLLATE_API
LR_LOCALE_API int __cdecl _strcoll_l(const char *a, const char *b, lr_locale_t locale);
LR_LOCALE_API int __cdecl _wcscoll_l(const lr_wchar_t *a, const lr_wchar_t *b, lr_locale_t locale);
LR_LOCALE_API lr_size_t __cdecl _strxfrm_l(char *dst, const char *src, lr_size_t count, lr_locale_t locale);
LR_LOCALE_API lr_size_t __cdecl _wcsxfrm_l(lr_wchar_t *dst, const lr_wchar_t *src, lr_size_t count,
                             lr_locale_t locale);

LR_LOCALE_API long long __cdecl _strtoi64_l(const char *text, char **end, int base, lr_locale_t locale);
LR_LOCALE_API unsigned long long __cdecl _strtoui64_l(const char *text, char **end, int base, lr_locale_t locale);

LR_LOCALE_API double __cdecl _strtod_l(const char *text, char **end, lr_locale_t locale);
LR_LOCALE_API int __cdecl _sscanf_l(const char *text, const char *format, lr_locale_t locale, ...);

struct lr_tm;
LR_LOCALE_API lr_size_t __cdecl _strftime_l(char *, lr_size_t, const char *,
                                             const struct lr_tm *, lr_locale_t);
LR_LOCALE_API lr_size_t __cdecl _wcsftime_l(lr_wchar_t *, lr_size_t, const lr_wchar_t *,
                                             const struct lr_tm *, lr_locale_t);
#undef LR_LOCALE_API

/* Call once after all threads have stopped using locale functions. */
void __cdecl lr_locale_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
