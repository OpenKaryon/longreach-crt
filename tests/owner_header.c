// SPDX-License-Identifier: MIT
/* An owner can include just h5.h, without any LR locale or FILE types. */
#include <longreach/h5.h>

void finish_image(void)
{
    lr_thread_shutdown();
    lr_stdio_shutdown();
    lr_locale_shutdown();
}
