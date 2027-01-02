#ifndef ZARYAWM_KEYBOARD
#define ZARYAWM_KEYBOARD

#include <xcb/xkb.h>
#include <stdlib.h>

#include "def.h"
#include "wm.h"


void keyboard_init();
void handle_key_press();

#endif
