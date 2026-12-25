#ifndef ZARYAWM_WINDOWCTL_H
#define ZARYAWM_WINDOWCTL_H

#include <xcb/xcb.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>

#include "wm.h"
#include "visual.h"


typedef struct window_struct window_t;

typedef enum
{
    WithdrawnState = (uint32_t)0, // не отображается
    NormalState = (uint32_t)1, // показано
    IconicState = (uint32_t)3 // свёрнуто в иконку
} wm_state_t;


void window_create(xcb_connection_t *conn, xcb_window_t client, xcb_screen_t *screen);
void window_map(xcb_connection_t *conn, xcb_window_t w, xcb_window_t root, xcb_window_t *active_window);
void window_list_update(xcb_connection_t *conn, xcb_window_t root);
void window_set_active(xcb_connection_t *conn, xcb_window_t root, xcb_window_t window, xcb_window_t *active_window);
void window_configure(xcb_connection_t *conn, xcb_window_t client, xcb_window_t root, uint32_t width, uint32_t height, uint32_t x, uint32_t y, uint32_t vmask);
void window_draw_frame(xcb_connection_t *conn, xcb_window_t frame);
void window_handle_click(xcb_connection_t *conn, xcb_button_press_event_t *event, xcb_window_t root, xcb_window_t *active_window, xcb_screen_t *screen);
void window_remove(xcb_connection_t *conn, xcb_window_t window);
void window_handle_btn_release(xcb_connection_t *conn);
void window_handle_motion(xcb_connection_t *conn, xcb_motion_notify_event_t *event);
void window_unmap(xcb_connection_t *conn, xcb_window_t client);
void window_handle_enter(xcb_connection_t *conn, xcb_enter_notify_event_t *event, xcb_window_t *active_window, xcb_window_t root);
void window_set_wm_state(xcb_connection_t *conn, xcb_window_t window, wm_state_t state);
void window_handle_msg(xcb_connection_t *conn, xcb_client_message_event_t *msg, xcb_window_t *active_window, xcb_window_t root, xcb_screen_t *screen);
void window_handle_leave(xcb_connection_t *conn, xcb_leave_notify_event_t *event);
void window_update_workarea(xcb_connection_t *conn, xcb_window_t root, xcb_screen_t *screen);
void window_read_struts(xcb_connection_t *conn, xcb_window_t client);
void window_update_workarea(xcb_connection_t *conn, xcb_window_t root, xcb_screen_t *screen);
void window_apply_pending_motion(xcb_connection_t *conn);

#endif
