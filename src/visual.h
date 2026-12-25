#ifndef ZARYAWM_VISUAL_H
#define ZARYAWM_VISUAL_H

#include <xcb/xcb.h>

#include "wm.h"


extern xcb_alloc_color_reply_t *color_bg;
extern xcb_alloc_color_reply_t *color_btn_close;
extern xcb_alloc_color_reply_t *color_btn_max;
extern xcb_alloc_color_reply_t *color_btn_min;
extern xcb_gcontext_t gc_btn_close;
extern xcb_gcontext_t gc_btn_max;
extern xcb_gcontext_t gc_btn_min;
extern xcb_gcontext_t gc_bg;
extern xcb_font_t font_cursor;
extern xcb_cursor_t cursor_hand;
extern xcb_cursor_t cursor_std;
extern xcb_cursor_t cursor_rr;
extern xcb_cursor_t cursor_rl;
extern xcb_cursor_t cursor_rd;
extern xcb_cursor_t cursor_rdr;
extern xcb_cursor_t cursor_rdl;


void init_visual(xcb_connection_t *conn, xcb_screen_t *screen);
void draw_circle(xcb_connection_t *conn, xcb_drawable_t d, xcb_gcontext_t gc, int16_t x, int16_t y, uint16_t diameter);

#endif
