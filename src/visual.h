#ifndef ZARYAWM_VISUAL_H
#define ZARYAWM_VISUAL_H

#include "def.h"
#include "wm.h"


void visual_init();
void visual_draw_circle(xcb_drawable_t d, xcb_gcontext_t gc, int16_t x, int16_t y, uint16_t diameter);

#endif
