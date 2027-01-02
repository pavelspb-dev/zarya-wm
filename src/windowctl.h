#ifndef ZARYAWM_WINDOWCTL
#define ZARYAWM_WINDOWCTL

#define MWM_HINTS_FUNCTIONS (1u << 0)
#define MWM_HINTS_DECORATIONS (1u << 1)

#define MWM_FUNC_ALL (1u << 0)
#define MWM_FUNC_RESIZE (1u << 1)
#define MWM_FUNC_MOVE (1u << 2)
#define MWM_FUNC_MINIMIZE (1u << 3)
#define MWM_FUNC_MAXIMIZE (1u << 4)
#define MWM_FUNC_CLOSE (1u << 5)

#define MWM_DECOR_ALL (1u << 0)
#define MWM_DECOR_BORDER (1u << 1)
#define MWM_DECOR_TITLE (1u << 3)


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
