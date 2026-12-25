#include "visual.h"


xcb_font_t font_cursor;
xcb_cursor_t cursor_hand;
xcb_cursor_t cursor_std;
xcb_cursor_t cursor_rr;
xcb_cursor_t cursor_rl;
xcb_cursor_t cursor_rd;
xcb_cursor_t cursor_rdr;
xcb_cursor_t cursor_rdl;

xcb_alloc_color_reply_t *color_bg;
xcb_alloc_color_reply_t *color_btn_close;
xcb_alloc_color_reply_t *color_btn_max;
xcb_alloc_color_reply_t *color_btn_min;

xcb_gcontext_t gc_btn_close = XCB_NONE;
xcb_gcontext_t gc_btn_max = XCB_NONE;
xcb_gcontext_t gc_btn_min = XCB_NONE;
xcb_gcontext_t gc_bg = XCB_NONE;


static inline uint16_t c8(uint8_t v) {return (uint16_t)(v * 257u);}

void init_visual(xcb_connection_t *conn, xcb_screen_t *screen)
{
    // цвета
    xcb_alloc_color_cookie_t c1 = xcb_alloc_color(conn, screen->default_colormap, c8(73), c8(74), c8(84));
    xcb_alloc_color_cookie_t c4 = xcb_alloc_color(conn, screen->default_colormap, c8(214), c8(17), c8(30));
    xcb_alloc_color_cookie_t c5 = xcb_alloc_color(conn, screen->default_colormap, c8(64), c8(180), c8(63));
    xcb_alloc_color_cookie_t c6 = xcb_alloc_color(conn, screen->default_colormap, c8(207), c8(215), c8(87));

    color_bg = xcb_alloc_color_reply(conn, c1, NULL);
    color_btn_close = xcb_alloc_color_reply(conn, c4, NULL);
    color_btn_max = xcb_alloc_color_reply(conn, c5, NULL);
    color_btn_min = xcb_alloc_color_reply(conn, c6, NULL);
    
    if (!color_bg || !color_btn_close || !color_btn_max || !color_btn_min)
    {
        wm_log(ERROR, "Не удалось загрузить цвет(а).");
        wm_exit(conn, 1);
    }

    // графические контексты
    const uint32_t mask = XCB_GC_FOREGROUND | XCB_GC_GRAPHICS_EXPOSURES;

    gc_btn_close = xcb_generate_id(conn);    
    uint32_t values1[] = {color_btn_close->pixel, 0};
    xcb_create_gc(conn, gc_btn_close, screen->root, mask, values1);

    gc_btn_max = xcb_generate_id(conn);    
    uint32_t values2[] = {color_btn_max->pixel, 0};
    xcb_create_gc(conn, gc_btn_max, screen->root, mask, values2);

    gc_btn_min = xcb_generate_id(conn);    
    uint32_t values3[] = {color_btn_min->pixel, 0};
    xcb_create_gc(conn, gc_btn_min, screen->root, mask, values3);

    gc_bg = xcb_generate_id(conn);
    uint32_t values4[] = {color_bg->pixel, 0};
    xcb_create_gc(conn, gc_bg, screen->root, mask, values4);

    // курсоры
    font_cursor = xcb_generate_id(conn);
    xcb_open_font(conn, font_cursor, strlen("cursor"), "cursor");

    cursor_hand = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_hand, font_cursor, font_cursor, 60, 61, 0, 0, 0, 65535, 65535, 65535);

    cursor_std = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_std, font_cursor, font_cursor, 68, 69, 0, 0, 0, 65535, 65535, 65535);

    cursor_rr = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_rr, font_cursor, font_cursor, 96, 97, 0, 0, 0, 65535, 65535, 65535);

    cursor_rl = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_rl, font_cursor, font_cursor, 70, 71, 0, 0, 0, 65535, 65535, 65535);

    cursor_rd = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_rd, font_cursor, font_cursor, 16, 17, 0, 0, 0, 65535, 65535, 65535);

    cursor_rdr = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_rdr, font_cursor, font_cursor, 14, 15, 0, 0, 0, 65535, 65535, 65535);

    cursor_rdl = xcb_generate_id(conn);
    xcb_create_glyph_cursor(conn, cursor_rdl, font_cursor, font_cursor, 12, 13, 0, 0, 0, 65535, 65535, 65535);
}

void draw_circle(xcb_connection_t *conn, xcb_drawable_t d, xcb_gcontext_t gc, int16_t x, int16_t y, uint16_t diameter)
{
    xcb_arc_t arc = {
        .x = x,
        .y = y,
        .width = diameter,
        .height = diameter,
        .angle1 = 0,
        .angle2 = 360 * 64
    };

    xcb_poly_fill_arc(conn, d, gc, 1, &arc);
}
