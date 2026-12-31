#include "ewmh.h"

void update_workarea()
{
    uint32_t workarea[4] = {wm.strut_left, wm.strut_top, wm.screen->width_in_pixels  - wm.strut_left - wm.strut_right, wm.screen->height_in_pixels - \
                            wm.strut_top  - wm.strut_bottom};
    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_workarea, XCB_ATOM_CARDINAL, 32, 4, workarea);
}

void set_active_window(xcb_window_t window)
{
    wm.active_window = window;
    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_active_window, XCB_ATOM_WINDOW, 32, 1, &wm.active_window);
}

void update_windows_list()
{
    window_t *tmp_ptr = wm.window_ptr;
    int count = 0;

    while (tmp_ptr)
    {
        if (tmp_ptr->support_active)
        {
            count++;
        }

        if (tmp_ptr->next != NULL)
        {
            tmp_ptr = tmp_ptr->next;
        }
        else {break;}
    }

    tmp_ptr = wm.window_ptr;

    if (count == 0)
    {
        xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_client_list, XCB_ATOM_WINDOW, 32, 0, NULL);
        xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_client_list_stacking, XCB_ATOM_WINDOW, 32, 0, NULL);
        return;
    }

    xcb_window_t data[count];

    for (int i = 0; i < count; )
    {
        if (tmp_ptr->support_active)
        {
            data[i++] = tmp_ptr->client;
        }
        tmp_ptr = tmp_ptr->next;
    }

	xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_client_list, XCB_ATOM_WINDOW, 32, count, data);
	xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, wm.root, wm.atoms.net_client_list_stacking, XCB_ATOM_WINDOW, 32, count, data);
}

void set_window_state(xcb_window_t window, wm_state_t state)
{
    uint32_t data[] = {state, 0}; // {state, icon_window=0}
    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window, wm.atoms.wm_state, wm.atoms.wm_state, 32, 2, data);
}

void read_struts(xcb_window_t client)
{
    xcb_get_property_cookie_t cookie = xcb_get_property(wm.conn, 0, client, wm.atoms.net_wm_strut_partial, XCB_ATOM_CARDINAL, 0, 12);
    xcb_get_property_reply_t *reply = xcb_get_property_reply(wm.conn, cookie, NULL);
    if (reply && reply->type == XCB_ATOM_CARDINAL && reply->format == 32 && reply->value_len == 12)
    {
        uint32_t *s = (uint32_t *)xcb_get_property_value(reply);
        wm.strut_left = s[0];
        wm.strut_right = s[1];
        wm.strut_top = s[2];
        wm.strut_bottom = s[3];
    }
    free(reply);
}
