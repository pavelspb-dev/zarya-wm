#include "visual.h"


static inline uint16_t c8(uint8_t v) {return (uint16_t)(v * 257u);}

void visual_init()
{
    // цвета
    xcb_alloc_color_cookie_t c1 = xcb_alloc_color(wm.conn, wm.screen->default_colormap, c8(73), c8(74), c8(84));
    xcb_alloc_color_cookie_t c4 = xcb_alloc_color(wm.conn, wm.screen->default_colormap, c8(214), c8(17), c8(30));
    xcb_alloc_color_cookie_t c5 = xcb_alloc_color(wm.conn, wm.screen->default_colormap, c8(64), c8(180), c8(63));
    xcb_alloc_color_cookie_t c6 = xcb_alloc_color(wm.conn, wm.screen->default_colormap, c8(207), c8(215), c8(87));

    wm.visual.color_bg = xcb_alloc_color_reply(wm.conn, c1, NULL);
    wm.visual.color_btn_close = xcb_alloc_color_reply(wm.conn, c4, NULL);
    wm.visual.color_btn_max = xcb_alloc_color_reply(wm.conn, c5, NULL);
    wm.visual.color_btn_min = xcb_alloc_color_reply(wm.conn, c6, NULL);
    
    if (!wm.visual.color_bg || !wm.visual.color_btn_close || !wm.visual.color_btn_max || !wm.visual.color_btn_min)
    {
        wm_log(ERROR, "Не удалось загрузить цвет(а).");
        wm_exit(1);
    }

    // графические контексты
    const uint32_t mask = XCB_GC_FOREGROUND | XCB_GC_GRAPHICS_EXPOSURES;

    wm.visual.gc_btn_close = xcb_generate_id(wm.conn);    
    uint32_t values1[] = {wm.visual.color_btn_close->pixel, 0};
    xcb_create_gc(wm.conn, wm.visual.gc_btn_close, wm.root, mask, values1);

    wm.visual.gc_btn_max = xcb_generate_id(wm.conn);
    uint32_t values2[] = {wm.visual.color_btn_max->pixel, 0};
    xcb_create_gc(wm.conn, wm.visual.gc_btn_max, wm.root, mask, values2);

    wm.visual.gc_btn_min = xcb_generate_id(wm.conn);    
    uint32_t values3[] = {wm.visual.color_btn_min->pixel, 0};
    xcb_create_gc(wm.conn, wm.visual.gc_btn_min, wm.root, mask, values3);

    wm.visual.gc_bg = xcb_generate_id(wm.conn);
    uint32_t values4[] = {wm.visual.color_bg->pixel, 0};
    xcb_create_gc(wm.conn, wm.visual.gc_bg, wm.root, mask, values4);

    // курсоры
    wm.visual.font_cursor = xcb_generate_id(wm.conn);
    xcb_open_font(wm.conn, wm.visual.font_cursor, strlen("cursor"), "cursor");

    wm.visual.cursor_hand = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_hand, wm.visual.font_cursor, wm.visual.font_cursor, 60, 61, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_std = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_std, wm.visual.font_cursor, wm.visual.font_cursor, 68, 69, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_rr = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_rr, wm.visual.font_cursor, wm.visual.font_cursor, 96, 97, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_rl = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_rl, wm.visual.font_cursor, wm.visual.font_cursor, 70, 71, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_rd = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_rd, wm.visual.font_cursor, wm.visual.font_cursor, 16, 17, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_rdr = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_rdr, wm.visual.font_cursor, wm.visual.font_cursor, 14, 15, 0, 0, 0, 65535, 65535, 65535);

    wm.visual.cursor_rdl = xcb_generate_id(wm.conn);
    xcb_create_glyph_cursor(wm.conn, wm.visual.cursor_rdl, wm.visual.font_cursor, wm.visual.font_cursor, 12, 13, 0, 0, 0, 65535, 65535, 65535);
}

void visual_draw_circle(xcb_drawable_t d, xcb_gcontext_t gc, int16_t x, int16_t y, uint16_t diameter)
{
    xcb_arc_t arc = {
        .x = x,
        .y = y,
        .width = diameter,
        .height = diameter,
        .angle1 = 0,
        .angle2 = 360 * 64
    };

    xcb_poly_fill_arc(wm.conn, d, gc, 1, &arc);
}
