// SPDX-License-Identifier: MIT
#ifndef LONGREACH_STANDARD_H
#define LONGREACH_STANDARD_H

#ifdef __cplusplus
extern "C" {
#endif

enum { LR_INPUT = 0, LR_OUTPUT = 1, LR_ERROR = 2 };
/* Borrow one image-local msvcrt FILE. May return NULL without a handle. */
void *__cdecl lr_standard_file(unsigned index);
/* After joining users, before lr_stdio_shutdown or changing redirection. */
int __cdecl lr_close_standard_files(void);

#ifdef __cplusplus
}
#endif

/* Opt in after declaring FILE. All users must follow the same protocol. */
#ifdef LR_USE_STANDARD_FILES
#undef stdin
#undef stdout
#undef stderr
#define stdin ((FILE *)lr_standard_file(LR_INPUT))
#define stdout ((FILE *)lr_standard_file(LR_OUTPUT))
#define stderr ((FILE *)lr_standard_file(LR_ERROR))
#endif
#endif
