#include "windowctl.h"


static inline bool is_support_wm_delete_window(xcb_window_t client)
{
    bool result = false;
    xcb_get_property_cookie_t cookie = xcb_get_property(wm.conn, 0, client, wm.atoms.wm_protocols, XCB_ATOM_ATOM, 0, 1000);
    xcb_get_property_reply_t *reply = xcb_get_property_reply(wm.conn, cookie, NULL);
    if (reply && reply->type == XCB_ATOM_ATOM && reply->format == 32 && reply->value_len > 0)
    {
        xcb_atom_t *protocols = (xcb_atom_t *)xcb_get_property_value(reply);
        int count = xcb_get_property_value_length(reply) / (int)sizeof(xcb_atom_t);

        for (int i = 0; i < count; i++)
        {
            if (protocols[i] == wm.atoms.wm_delete_window)
            {
                result = true;
                break;
            }
        }
    }
    free(reply);

    return result;
}

static inline xcb_atom_t get_client_type(xcb_window_t client)
{
    xcb_atom_t result = wm.atoms.net_wm_window_type_normal;
    xcb_get_property_cookie_t type_cookie = xcb_get_property(wm.conn, 0, client, wm.atoms.net_wm_window_type, XCB_ATOM_ATOM, 0, 1000);
    xcb_get_property_reply_t *type_reply = xcb_get_property_reply(wm.conn, type_cookie, NULL);
    if (type_reply && type_reply->type == XCB_ATOM_ATOM && type_reply->format == 32 && type_reply->value_len > 0)
    {
        xcb_atom_t *types = (xcb_atom_t *)xcb_get_property_value(type_reply);

        for (uint32_t i = 0; i < type_reply->value_len; i++)
        {
            if (types[i] == wm.atoms.net_wm_window_type_desktop ||
                types[i] == wm.atoms.net_wm_window_type_dock ||
                types[i] == wm.atoms.net_wm_window_type_toolbar ||
                types[i] == wm.atoms.net_wm_window_type_menu ||
                types[i] == wm.atoms.net_wm_window_type_utility ||
                types[i] == wm.atoms.net_wm_window_type_splash ||
                types[i] == wm.atoms.net_wm_window_type_dialog ||
                types[i] == wm.atoms.net_wm_window_type_normal)
            {
                result = types[i];
                break;
            }
        }
    }
    free(type_reply);

    return result;
}

static inline void cfg_window_features(window_t *window, xcb_atom_t client_type)
{
    if (client_type == wm.atoms.net_wm_window_type_desktop)
    {
        window->support_decor = SUPPORT_DESKTOP_DECOR;
        window->support_maximize = SUPPORT_DESKTOP_MAXIMIZE;
        window->support_minimize = SUPPORT_DESKTOP_MINIMIZE;
        window->support_active = SUPPORT_DESKTOP_ACTIVE;
        window->support_resize = SUPPORT_DESKTOP_RESIZE;
        window->support_move = SUPPORT_DESKTOP_MOVE;
        window->stack = DESKTOP_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_dialog)
    {
        window->support_decor = SUPPORT_DIALOG_DECOR;
        window->support_maximize = SUPPORT_DIALOG_MAXIMIZE;
        window->support_minimize = SUPPORT_DIALOG_MINIMIZE;
        window->support_active = SUPPORT_DIALOG_ACTIVE;
        window->support_resize = SUPPORT_DIALOG_RESIZE;
        window->support_move = SUPPORT_DIALOG_MOVE;
        window->stack = DIALOG_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_dock)
    {
        window->support_decor = SUPPORT_DOCK_DECOR;
        window->support_maximize = SUPPORT_DOCK_MAXIMIZE;
        window->support_minimize = SUPPORT_DOCK_MINIMIZE;
        window->support_active = SUPPORT_DOCK_ACTIVE;
        window->support_resize = SUPPORT_DOCK_RESIZE;
        window->support_move = SUPPORT_DOCK_MOVE;
        window->stack = DOCK_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_menu)
    {
        window->support_decor = SUPPORT_MENU_DECOR;
        window->support_maximize = SUPPORT_MENU_MAXIMIZE;
        window->support_minimize = SUPPORT_MENU_MINIMIZE;
        window->support_active = SUPPORT_MENU_ACTIVE;
        window->support_resize = SUPPORT_MENU_RESIZE;
        window->support_move = SUPPORT_MENU_MOVE;
        window->stack = MENU_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_normal)
    {
        window->support_decor = SUPPORT_NORMAL_DECOR;
        window->support_maximize = SUPPORT_NORMAL_MAXIMIZE;
        window->support_minimize = SUPPORT_NORMAL_MINIMIZE;
        window->support_active = SUPPORT_NORMAL_ACTIVE;
        window->support_resize = SUPPORT_NORMAL_RESIZE;
        window->support_move = SUPPORT_NORMAL_MOVE;
        window->stack = NORMAL_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_splash)
    {
        window->support_decor = SUPPORT_SPLASH_DECOR;
        window->support_maximize = SUPPORT_SPLASH_MAXIMIZE;
        window->support_minimize = SUPPORT_SPLASH_MINIMIZE;
        window->support_active = SUPPORT_SPLASH_ACTIVE;
        window->support_resize = SUPPORT_SPLASH_RESIZE;
        window->support_move = SUPPORT_SPLASH_MOVE;
        window->stack = SPLASH_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_toolbar)
    {
        window->support_decor = SUPPORT_TOOLBAR_DECOR;
        window->support_maximize = SUPPORT_TOOLBAR_MAXIMIZE;
        window->support_minimize = SUPPORT_TOOLBAR_MINIMIZE;
        window->support_active = SUPPORT_TOOLBAR_ACTIVE;
        window->support_resize = SUPPORT_TOOLBAR_RESIZE;
        window->support_move = SUPPORT_TOOLBAR_MOVE;
        window->stack = TOOLBAR_STACK_MODE;
    }
    else if (client_type == wm.atoms.net_wm_window_type_utility)
    {
        window->support_decor = SUPPORT_UTILITY_DECOR;
        window->support_maximize = SUPPORT_UTILITY_MAXIMIZE;
        window->support_minimize = SUPPORT_UTILITY_MINIMIZE;
        window->support_active = SUPPORT_UTILITY_ACTIVE;
        window->support_resize = SUPPORT_UTILITY_RESIZE;
        window->support_move = SUPPORT_UTILITY_MOVE;
        window->stack = UTILITY_STACK_MODE;
    }
}


window_t *window_find_by_frame(xcb_window_t frame)
{
    for (window_t *w = wm.window_ptr; w; w=w->next)
    {
        if (w->frame == frame) {return w;}
    }

    return NULL;
}

window_t *window_find_by_client(xcb_window_t client)
{
    for (window_t *w = wm.window_ptr; w; w=w->next)
    {
        if (w->client == client) {return w;}
    }

    return NULL;
}

void window_maximize(window_t *window)
{
    if (window->maximized) {return;}

    window->maximized = true;
    window->saved.x = window->current.x;
    window->saved.y = window->current.y;
    window->saved.width = window->current.width;
    window->saved.height = window->current.height;

    window->current.x = 0;
    window->current.y = 0;
    window->current.width = wm.screen->width_in_pixels;
    window->current.height = wm.screen->height_in_pixels;

    int w = wm.screen->width_in_pixels - wm.strut_left - wm.strut_right;
    int h = wm.screen->height_in_pixels - wm.strut_top - wm.strut_bottom;

    uint32_t vals_frame[] = {wm.strut_left, wm.strut_top, w, h};
    xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals_frame);

    uint32_t vals_window[] = {BORDER_WIDTH, HEADER_HEIGHT, w - 2 * BORDER_WIDTH, h - HEADER_HEIGHT - BORDER_WIDTH};
    xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals_window);

    xcb_atom_t states_array[] = {wm.atoms.net_wm_state_maximized_horz, wm.atoms.net_wm_state_maximized_vert};
    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 2, states_array);
}

void window_restore(window_t *window)
{
    if (!(window->maximized)) return;

    window->maximized = false;
    window->current.x = window->saved.x;
    window->current.y = window->saved.y;
    window->current.width = window->saved.width;
    window->current.height = window->saved.height;

    uint32_t vals_window[] = {BORDER_WIDTH, HEADER_HEIGHT, window->saved.width - 2 * BORDER_WIDTH,
                                window->saved.height - HEADER_HEIGHT - BORDER_WIDTH};
    xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | \
                            XCB_CONFIG_WINDOW_HEIGHT, vals_window);

    uint32_t vals_frame[] = {window->saved.x, window->saved.y, window->saved.width, window->saved.height};
    xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | \
                            XCB_CONFIG_WINDOW_HEIGHT, vals_frame);

    xcb_delete_property(wm.conn, window->client, wm.atoms.net_wm_state);
}

void window_new(xcb_window_t client)
{
    window_t *new_window = malloc(sizeof(window_t));
    if (!new_window)
    {
        wm_log(ERROR, "Не удалось выделить память.");
        wm_exit(1);
    }

    cfg_window_features(new_window, get_client_type(client));

    new_window->support_wm_delete_window = is_support_wm_delete_window(client);

    xcb_get_property_cookie_t cookie = xcb_get_property(wm.conn, 0, client, wm.atoms.motif_wm_hints, wm.atoms.motif_wm_hints, 0, 5);
    xcb_get_property_reply_t *motif_props_reply = xcb_get_property_reply(wm.conn, cookie, NULL);

    if (motif_props_reply && motif_props_reply->type == wm.atoms.motif_wm_hints && motif_props_reply->format == 32 && motif_props_reply->value_len >= 5)
    {
        uint32_t *props = (uint32_t *)xcb_get_property_value(motif_props_reply);
        uint32_t flags = props[0];
        uint32_t functions = props[1];
        uint32_t decorations = props[2];

        if (flags & MWM_HINTS_FUNCTIONS)
        {
            uint32_t funcs = functions;
            if (funcs & MWM_FUNC_ALL)
            {
                funcs = (MWM_FUNC_RESIZE | MWM_FUNC_MOVE | MWM_FUNC_MINIMIZE | MWM_FUNC_MAXIMIZE | MWM_FUNC_CLOSE) & ~funcs;
            }

            new_window->support_maximize = funcs & MWM_FUNC_MAXIMIZE;
            new_window->support_minimize = funcs & MWM_FUNC_MINIMIZE;
            new_window->support_move = funcs & MWM_FUNC_MOVE;
            new_window->support_resize = funcs & MWM_FUNC_RESIZE;
        }

        if (flags & MWM_HINTS_DECORATIONS)
        {
            uint32_t decor = decorations;
            if (decor & MWM_DECOR_ALL)
            {
                decor = ~decor;
            }

            if (!(decor & MWM_DECOR_TITLE))
            {
                new_window->support_decor = false;
            }
        }
    }
    free(motif_props_reply);


    new_window->client = client;
    new_window->frame = XCB_NONE;
    new_window->maximized = false;
    new_window->active = false;
    new_window->parent = NULL;


    // получение геометрии клиента
    xcb_get_geometry_cookie_t client_geometry_cookie = xcb_get_geometry(wm.conn, new_window->client);
    xcb_get_geometry_reply_t *client_geometry = xcb_get_geometry_reply(wm.conn, client_geometry_cookie, NULL);
    if (!client_geometry)
    {
        wm_log(ERROR, "Не удалось получить геометрию клиента.");
        return;
    }

    new_window->current.width = client_geometry->width + (new_window->support_decor? 2*BORDER_WIDTH:0);
    new_window->current.height = client_geometry->height + (new_window->support_decor? (HEADER_HEIGHT + BORDER_WIDTH):0);
    new_window->current.x = client_geometry->x;
    new_window->current.y = client_geometry->y;

    free(client_geometry);

    new_window->saved.width = new_window->current.width;
    new_window->saved.height = new_window->current.height;
    new_window->saved.x = new_window->current.x;
    new_window->saved.y = new_window->current.y;

    if (new_window->support_decor)
    {
        // создаём фрейм
        new_window->frame = xcb_generate_id(wm.conn);
        const uint32_t mask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
        const uint32_t values[] = {
            wm.visual.color_bg->pixel,
            XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_BUTTON_PRESS | \
            XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_ENTER_WINDOW | XCB_EVENT_MASK_LEAVE_WINDOW };

        xcb_void_cookie_t create_frame_cookie = xcb_create_window_checked(wm.conn, XCB_COPY_FROM_PARENT, new_window->frame, wm.screen->root, \
                                                    new_window->current.x, new_window->current.y, new_window->current.width, new_window->current.height, 0, \
                                                    XCB_WINDOW_CLASS_INPUT_OUTPUT, wm.screen->root_visual, mask, values);
        xcb_generic_error_t *error = xcb_request_check(wm.conn, create_frame_cookie);
        if (error)
        {
            wm_log(ERROR, "Не удалось создать рамку.");
            free(error);
            wm_exit(1);
        }
    }
    else {new_window->frame = XCB_NONE;}


    if (wm.window_ptr) {new_window->next = wm.window_ptr; wm.window_ptr->parent = new_window;}
    else {new_window->next = NULL;}

    wm.window_ptr = new_window;

    // настройка
    const uint32_t zero = 0;
    xcb_configure_window(wm.conn, new_window->client, XCB_CONFIG_WINDOW_BORDER_WIDTH, &zero);
    set_window_state(new_window->client, NormalState);
    xcb_change_window_attributes(wm.conn, new_window->client, XCB_CW_EVENT_MASK, &(uint32_t){XCB_EVENT_MASK_PROPERTY_CHANGE});

    read_struts(client);
    update_workarea();
}

void window_map(window_t *window)
{
    if (window->support_decor)
    {
        xcb_void_cookie_t map_cookie1 = xcb_map_window_checked(wm.conn, window->frame);
        xcb_generic_error_t *e1 = xcb_request_check(wm.conn, map_cookie1);
        if (e1) {wm_log(ERROR, "MapWindow(frame) error=%u", e1->error_code);free(e1);}
    }

    xcb_void_cookie_t map_cookie2 = xcb_map_window_checked(wm.conn, window->client);
    xcb_generic_error_t *e2 = xcb_request_check(wm.conn, map_cookie2);
    if (e2) {wm_log(ERROR, "MapWindow(client) error=%u", e2->error_code);free(e2);}

    if (window->stack == STACK_DOWN)
    {
        window_down(window);
    }
    else
    {
        window_up(window);
    }
}

void window_unmap(window_t *window)
{
    if (!window) {return;}

    xcb_unmap_window(wm.conn, window->client);
    if (window->support_decor) {xcb_unmap_window(wm.conn, window->frame);}

    xcb_atom_t states_array[] = {wm.atoms.net_wm_state_hidden};
    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);
}

void window_reparent2frame(window_t *window)
{
    if (window->support_decor)
    {
        xcb_void_cookie_t reparent_cookie = xcb_reparent_window_checked(wm.conn, window->client, window->frame, BORDER_WIDTH, HEADER_HEIGHT);
        xcb_generic_error_t *reparent_err = xcb_request_check(wm.conn, reparent_cookie);
        if (reparent_err)
        {
            wm_log(ERROR, "Reparent error: %d", reparent_err->error_code);
            free(reparent_err);
            xcb_destroy_window(wm.conn, window->frame);
            wm_exit(1);
        }
    }
}

void window_up(window_t *window)
{
    const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
    xcb_configure_window(wm.conn, (window->support_decor? window->frame:window->client), XCB_CONFIG_WINDOW_STACK_MODE, stack);
}

void window_down(window_t *window)
{
    const uint32_t stack[] = {XCB_STACK_MODE_BELOW};
    xcb_configure_window(wm.conn, (window->support_decor? window->frame:window->client), XCB_CONFIG_WINDOW_STACK_MODE, stack);
}

void window_delete(window_t *window)
{
    if (window->support_wm_delete_window)
    {
        xcb_client_message_event_t msg = {
            .response_type = XCB_CLIENT_MESSAGE,
            .format = 32,
            .window = window->client,
            .type = wm.atoms.wm_protocols,
            .data = {.data32 = {wm.atoms.wm_delete_window, XCB_CURRENT_TIME}}
        };

        xcb_send_event(wm.conn, 0, window->client, XCB_EVENT_MASK_NO_EVENT, (const char *)&msg);
    }
    else
    {
        if (wm.active_window == window->client)
        {
            set_active_window(0);
        }
        if (wm.move.window == window)
        {
            wm.move.window = NULL;
        }
        if (wm.resize.window == window)
        {
            wm.resize.window = NULL;
        }

        if (window->parent)
        {
            window->parent->next = window->next;
        }
        else
        {
            wm.window_ptr = window->next;
        }

        if (window->next)
        {
            window->next->parent = window->parent;
        }

        update_windows_list();

        xcb_destroy_window(wm.conn, window->client);
        if (window->support_decor) {xcb_destroy_window(wm.conn, window->frame);}

        free(window);
    }
}

void window_apply_pending_motion()
{
    if (!wm.pending_motion) {return;}
    wm.pending_motion = false;

    if (wm.move.window)
    {
        window_t *w = wm.move.window;

        if (w->maximized)
        {
            w->maximized = false;
            xcb_delete_property(wm.conn, w->client, wm.atoms.net_wm_state);
        }

        w->current.x = wm.pending_x - wm.move.offset_x;
        w->current.y = wm.pending_y - wm.move.offset_y;

        uint32_t mvals[] = {w->current.x, w->current.y};
        xcb_configure_window(wm.conn, w->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y, mvals);
    }
    else if (wm.resize.window)
    {
        window_t *window = wm.resize.window;
        switch (wm.resize.type)
        {
            case RIGHT:
                int x_change_right = wm.pending_x - wm.resize.pos_x;
                if (!x_change_right) {break;}

                wm.resize.pos_x = wm.pending_x;

                if ((window->current.width + x_change_right) >= MIN_WINDOW_X)
                {
                    window->current.width += x_change_right;

                    uint32_t new_vals_frame[] = {window->current.width};
                    xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_WIDTH, new_vals_frame);
                    uint32_t new_vals[] = {window->current.width - (window->support_decor? (2 * BORDER_WIDTH):0)};
                    xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_WIDTH, new_vals);
                }
                            
                break;
                            
            case LEFT:
                int x_change_left = wm.pending_x - wm.resize.pos_x;
                if (!x_change_left) {break;}

                wm.resize.pos_x = wm.pending_x;

                if ((window->current.width - x_change_left) >= MIN_WINDOW_X)
                {
                    window->current.x += x_change_left;
                    window->current.width -= x_change_left;

                    uint32_t new_vals_frame[] = {window->current.x, window->current.width};
                    xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_WIDTH, new_vals_frame);
                    uint32_t new_vals[] = {window->current.width - (window->support_decor? (2 * BORDER_WIDTH):0)};
                    xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_WIDTH, new_vals);
                }
                break;
                            
            case DOWN:
                int y_change = wm.pending_y - wm.resize.pos_y;
                if (!y_change) {break;}

                wm.resize.pos_y = wm.pending_y;

                if ((window->current.height + y_change) >= MIN_WINDOW_Y)
                {
                    window->current.height += y_change;

                    uint32_t new_vals_frame[] = {window->current.height};
                    xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame);
                    uint32_t new_vals[] = {window->current.height - (window->support_decor? (BORDER_WIDTH + HEADER_HEIGHT):0)};
                    xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_HEIGHT, new_vals);
                }
                break;
                            
            case DOWN_LEFT:
                int y_change_left = wm.pending_y - wm.resize.pos_y;
                int x_change_down_left = wm.pending_x - wm.resize.pos_x;
                if (!x_change_down_left && !y_change_left) {break;}

                wm.resize.pos_x = wm.pending_x;
                wm.resize.pos_y = wm.pending_y;

                if ((window->current.height + y_change_left) >= MIN_WINDOW_Y)
                {
                    window->current.height += y_change_left;
                }

                if ((window->current.width - x_change_down_left) >= MIN_WINDOW_X)
                {
                    window->current.x += x_change_down_left;
                    window->current.width -= x_change_down_left;
                }

                uint32_t new_vals_frame_dl[] = {window->current.x, window->current.width, window->current.height};
                xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame_dl);
                uint32_t new_vals_dl[] = {window->current.width - (window->support_decor? (2 * BORDER_WIDTH):0), window->current.height - \
                                                                                    (window->support_decor? (BORDER_WIDTH + HEADER_HEIGHT):0)};

                xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_dl);

                break;
                            
            case DOWN_RIGHT:
                int y_change_right = wm.pending_y - wm.resize.pos_y;
                int x_change_down_right = wm.pending_x - wm.resize.pos_x;
                if (!x_change_down_right && !y_change_right) {break;}

                wm.resize.pos_x = wm.pending_x;
                wm.resize.pos_y = wm.pending_y;

                if ((window->current.height + y_change_right) >= MIN_WINDOW_Y)
                {
                    window->current.height += y_change_right;
                }

                if ((window->current.width + x_change_down_right) >= MIN_WINDOW_X)
                {
                    window->current.width += x_change_down_right;
                }

                uint32_t new_vals_frame_dr[] = {window->current.width, window->current.height};
                xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame_dr);
                uint32_t new_vals_dr[] = {window->current.width - (window->support_decor? (2 * BORDER_WIDTH):0), window->current.height - \
                                                                        (window->support_decor? (HEADER_HEIGHT + BORDER_WIDTH):0)};
                xcb_configure_window(wm.conn, window->client, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_dr);

                break;

            default:
                break;
        }
    }
}
