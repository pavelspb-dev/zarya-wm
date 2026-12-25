#ifndef ZARYAWM_WM_H
#define ZARYAWM_WM_H

#include <xcb/xcb.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>

#include "config.h"
#include "windowctl.h"


extern xcb_atom_t atom_net_supporting_wm_check;
extern xcb_atom_t atom_utf8_string;
extern xcb_atom_t atom_net_wm_name;
extern xcb_atom_t atom_wm_state;
extern xcb_atom_t atom_net_supported;
extern xcb_atom_t atom_net_client_list;
extern xcb_atom_t atom_net_client_list_stacking;
extern xcb_atom_t atom_net_active_window;
extern xcb_atom_t atom_wm_delete_window;
extern xcb_atom_t atom_wm_protocols;
extern xcb_atom_t atom_net_close_window;
extern xcb_atom_t atom_wm_change_state;
extern xcb_atom_t atom_net_wm_window_type;
extern xcb_atom_t atom_net_wm_window_type_desktop;
extern xcb_atom_t atom_net_wm_window_type_dock;
extern xcb_atom_t atom_net_wm_window_type_toolbar;
extern xcb_atom_t atom_net_wm_window_type_menu;
extern xcb_atom_t atom_net_wm_window_type_utility;
extern xcb_atom_t atom_net_wm_window_type_splash;
extern xcb_atom_t atom_net_wm_window_type_dialog;
extern xcb_atom_t atom_net_wm_window_type_normal;
extern xcb_atom_t atom_net_wm_state;
extern xcb_atom_t atom_net_wm_state_hidden;
extern xcb_atom_t atom_net_wm_state_maximized_vert;
extern xcb_atom_t atom_net_wm_state_maximized_horz;
extern xcb_atom_t atom_net_wm_state_fullscreen;
extern xcb_atom_t atom_net_wm_strut_partial;
extern xcb_atom_t atom_net_workarea;


typedef struct
{
    xcb_connection_t *conn;
    xcb_screen_t *screen;
    xcb_window_t root;
    xcb_window_t active_window;
} wm_struct;

typedef enum
{
    INFO = 1,
    ERROR = 2
} log_type;


void wm_init(wm_struct *wm);
void wm_log(log_type type, const char *msg, ...);
void wm_exit(xcb_connection_t *conn, int return_code);

#endif
