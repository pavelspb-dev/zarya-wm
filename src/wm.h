#ifndef ZARYAWM_WM
#define ZARYAWM_WM

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "def.h"
#include "ewmh.h"


void wm_init(wm_t *wm);
void wm_log(log_type_t type, const char *msg, ...);
[[noreturn]] void wm_exit(const int return_code);

#endif
