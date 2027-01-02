#include "keyboard.h"


static inline void toggle_layout()
{
    xcb_xkb_get_state_cookie_t cookie = xcb_xkb_get_state(wm.conn, XCB_XKB_ID_USE_CORE_KBD);
    xcb_xkb_get_state_reply_t *state = xcb_xkb_get_state_reply(wm.conn, cookie, NULL);
    if (!state) {return;}

    uint8_t target = state->group? 0:1;
    free(state);

    xcb_xkb_latch_lock_state(wm.conn, XCB_XKB_ID_USE_CORE_KBD, 0, 0, 1, target, 0, 0, 0);
    xcb_flush(wm.conn);
}

static inline void grab_combo(uint16_t mods, xcb_keycode_t key)
{
    if (!key) {return;}
    const uint16_t extra[4] = {0, XCB_MOD_MASK_LOCK, XCB_MOD_MASK_2, XCB_MOD_MASK_LOCK | XCB_MOD_MASK_2};
    for (int i = 0; i < 4; i++)
    {
        xcb_grab_key(wm.conn, 1, wm.root, mods | extra[i], key, XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC);
    }
}

static inline xcb_keycode_t find_keycode(xcb_keysym_t wanted, uint8_t min, uint8_t max, int per, xcb_keysym_t *syms)
{
    for (int k = min; k <= max; k++)
    {
        for (int i = 0; i < per; i++)
        {
            if (syms[(k - min) * per + i] == wanted)
            {
                return (xcb_keycode_t)k;
            }
        }
    }

    return 0;
}

void keyboard_init()
{
    xcb_xkb_use_extension_cookie_t xkb_cookie = xcb_xkb_use_extension(wm.conn, 1, 0);
    xcb_xkb_use_extension_reply_t *xkb_reply = xcb_xkb_use_extension_reply(wm.conn, xkb_cookie, NULL);
    if (xkb_reply && xkb_reply->supported)
    {
        wm.xkb = true;
        wm_log(INFO, "XKB поддерживается.");
    }
    else
    {
        wm.xkb = false;
        free(xkb_reply);
        wm_log(ERROR, "XKB не поддерживается.");
        return;
    }
    free(xkb_reply);

    const xcb_setup_t *setup = xcb_get_setup(wm.conn);
    uint8_t min = setup->min_keycode;
    uint8_t max = setup->max_keycode;

    xcb_get_keyboard_mapping_reply_t *map = xcb_get_keyboard_mapping_reply(wm.conn,
        xcb_get_keyboard_mapping(wm.conn, min, max - min + 1), NULL);
    if (!map) {return;}

    int per = map->keysyms_per_keycode;
    xcb_keysym_t *syms = xcb_get_keyboard_mapping_keysyms(map);

    #if defined(LAYOUT_SWITCH_ALT_SHIFT)
        grab_combo(XCB_MOD_MASK_1, find_keycode(0xffe1, min, max, per, syms));
        grab_combo(XCB_MOD_MASK_1, find_keycode(0xffe2, min, max, per, syms));
        grab_combo(XCB_MOD_MASK_SHIFT, find_keycode(0xffe9, min, max, per, syms));
        grab_combo(XCB_MOD_MASK_SHIFT, find_keycode(0xffea, min, max, per, syms));
    #endif

    #if defined(LAYOUT_SWITCH_SUPER_SPACE)
        grab_combo(XCB_MOD_MASK_4, find_keycode(0x0020, min, max, per, syms));
    #endif

    free(map);
}

void handle_key_press()
{
    if (wm.xkb) {toggle_layout();}
}
