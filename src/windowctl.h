#ifndef ZARYAWM_WINDOWCTL
#define ZARYAWM_WINDOWCTL

#include <stdlib.h>

#include "def.h"
#include "wm.h"


window_t *window_find_by_client(xcb_window_t client);
window_t *window_find_by_frame(xcb_window_t frame);
void window_map(window_t *window);
void window_unmap(window_t *window);
void window_new(xcb_window_t client);
void window_delete(window_t *window);
void window_up(window_t *window);
void window_down(window_t *window);
void window_reparent2frame(window_t *window);
void window_maximize(window_t *window);
void window_restore(window_t *window);
void window_apply_pending_motion();

#endif
