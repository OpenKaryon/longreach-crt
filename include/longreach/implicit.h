// SPDX-License-Identifier: MIT
#ifndef LONGREACH_IMPLICIT_H
#define LONGREACH_IMPLICIT_H
#include <longreach/locale.h>
#include <longreach/lconv.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Freestanding declarations for the optional implicit character profile. */
#ifdef LR_IMPLICIT_INDIRECT
#define LR_IMPLICIT_API __declspec(dllimport)
#else
#define LR_IMPLICIT_API
#endif

/* Some GNU clients use imported character and formatting calls with
   direct conversion and setlocale calls in the same translation unit. */
#ifdef LR_CTYPE_INDIRECT
#define LR_CLASS_API __declspec(dllimport)
#else
#define LR_CLASS_API LR_IMPLICIT_API
#endif

LR_CLASS_API int __cdecl _isctype(int c, int mask);
LR_CLASS_API int __cdecl iswctype(lr_wint_t c, unsigned short mask);

#define LR_CLASSIFIER(name) \
    LR_CLASS_API int __cdecl is##name(int c); \
    LR_CLASS_API int __cdecl isw##name(lr_wint_t c)

LR_CLASSIFIER(alnum);
LR_CLASSIFIER(alpha);
LR_CLASSIFIER(blank);
LR_CLASSIFIER(cntrl);
LR_CLASSIFIER(digit);
LR_CLASSIFIER(graph);
LR_CLASSIFIER(lower);
LR_CLASSIFIER(print);
LR_CLASSIFIER(punct);
LR_CLASSIFIER(space);
LR_CLASSIFIER(upper);
LR_CLASSIFIER(xdigit);

#undef LR_CLASSIFIER

LR_CLASS_API int __cdecl tolower(int c);
LR_CLASS_API int __cdecl toupper(int c);
LR_CLASS_API lr_wint_t __cdecl towlower(lr_wint_t c);
LR_CLASS_API lr_wint_t __cdecl towupper(lr_wint_t c);

#undef LR_CLASS_API

LR_IMPLICIT_API lr_size_t __cdecl mbstowcs(lr_wchar_t *out, const char *src, lr_size_t count);
LR_IMPLICIT_API lr_size_t __cdecl wcstombs(char *out, const lr_wchar_t *src, lr_size_t count);
LR_IMPLICIT_API int __cdecl mbtowc(lr_wchar_t *out, const char *src, lr_size_t count);
LR_IMPLICIT_API int __cdecl wctomb(char *out, lr_wchar_t unit);
LR_IMPLICIT_API lr_size_t __cdecl _mbslen(const unsigned char *src);

LR_IMPLICIT_API char *__cdecl setlocale(int category, const char *name);
LR_IMPLICIT_API lr_wchar_t *__cdecl _wsetlocale(int category, const lr_wchar_t *name);
#ifdef LR_LCONV_INDIRECT
__declspec(dllimport) struct lr_lconv *__cdecl localeconv(void);
#else
LR_IMPLICIT_API struct lr_lconv *__cdecl localeconv(void);
#endif

#undef LR_IMPLICIT_API

#ifdef __cplusplus
}
#endif
#endif
