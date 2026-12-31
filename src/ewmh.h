#ifndef ZARYAWM_EWMH
#define ZARYAWM_EWMH

#include <stdlib.h>

#include "def.h"


void update_workarea();
void set_active_window(xcb_window_t window);
void update_windows_list();
void set_window_state(xcb_window_t window, wm_state_t state);
void read_struts(xcb_window_t client);

#endif
