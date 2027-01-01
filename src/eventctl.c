#include "eventctl.h"

void handle_map_request(xcb_map_request_event_t *event)
{
    xcb_window_t client = event->window;

    window_t *window = window_find_by_client(client);
    if (window)
    {
        window_map(window);
        if (window->support_active)
        {
            xcb_set_input_focus(wm.conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
            set_active_window(client);
        }
        return;
    }

    window_new(client);

    window = window_find_by_client(client);
    if (!window)
    {
        wm_log(ERROR, "[MapRequestHandler] Не удалось найти окно по ID клиента!");
        return;
    }

    window_reparent2frame(window);

    window_map(window);

    if (window->support_active)
    {
        xcb_set_input_focus(wm.conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
        set_active_window(client);
    }

    update_windows_list();
}

void handle_configure_request(xcb_configure_request_event_t *event)
{
    xcb_window_t client = event->window;

    window_t *window = window_find_by_client(client);

    if (!window)
    {
        // это настройка до мапа
        uint32_t values[7];
        int n = 0;
        uint16_t mask = 0;

        if (event->value_mask & XCB_CONFIG_WINDOW_X)
        {
            values[n++] = event->x;
            mask |= XCB_CONFIG_WINDOW_X;
        }
        if (event->value_mask & XCB_CONFIG_WINDOW_Y)
        {
            values[n++] = event->y;
            mask |= XCB_CONFIG_WINDOW_Y;
        }
        if (event->value_mask & XCB_CONFIG_WINDOW_WIDTH)
        {
            values[n++] = event->width;
            mask |= XCB_CONFIG_WINDOW_WIDTH;
        }
        if (event->value_mask & XCB_CONFIG_WINDOW_HEIGHT)
        {
            values[n++] = event->height;
            mask |= XCB_CONFIG_WINDOW_HEIGHT;
        }

        xcb_configure_window(wm.conn, client, mask, values);
        return;
    }

    if (!window->support_decor) {return;}
    if (window->maximized) {return;}

    uint32_t vals[2];
    uint16_t cfg_mask = 0;
    int n = 0;
    if (event->value_mask & XCB_CONFIG_WINDOW_WIDTH) {vals[n++] = event->width; cfg_mask |= XCB_CONFIG_WINDOW_WIDTH;}
    if (event->value_mask & XCB_CONFIG_WINDOW_HEIGHT) {vals[n++] = event->height; cfg_mask |= XCB_CONFIG_WINDOW_HEIGHT;}
    if (cfg_mask) {xcb_configure_window(wm.conn, window->client, cfg_mask, vals);}

    // получение геометрии и координат клиента
    xcb_get_geometry_cookie_t client_geometry_cookie = xcb_get_geometry(wm.conn, window->client);
    xcb_translate_coordinates_cookie_t coords_cookie = xcb_translate_coordinates(wm.conn, window->client, wm.root, 0, 0);
    xcb_get_geometry_reply_t *client_geometry = xcb_get_geometry_reply(wm.conn, client_geometry_cookie, NULL);
    xcb_translate_coordinates_reply_t *coords = xcb_translate_coordinates_reply(wm.conn, coords_cookie, NULL);
    if (!client_geometry || !coords)
    {
        wm_log(ERROR, "Не удалось получить геометрию и/или координаты клиента.");
        return;
    }

    if (window->support_decor)
    {
        window->current.width = client_geometry->width + 2 * BORDER_WIDTH;
        window->current.height = client_geometry->height + BORDER_WIDTH + HEADER_HEIGHT;
        window->current.x = coords->dst_x - BORDER_WIDTH;
        window->current.y = coords->dst_y - HEADER_HEIGHT;
    }
    else
    {
        window->current.width = client_geometry->width;
        window->current.height = client_geometry->height;
        window->current.x = coords->dst_x;
        window->current.y = coords->dst_y;
    }

    if (event->value_mask & (XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT))
    {
        uint32_t new_size[] = {window->current.width, window->current.height};
        xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_size);
    }

    xcb_configure_notify_event_t conf_event = {
        .response_type = XCB_CONFIGURE_NOTIFY,
        .event = window->client,
        .window = window->client,
        .above_sibling = XCB_NONE,
        .x = coords->dst_x,
        .y = coords->dst_y,
        .width = client_geometry->width,
        .height = client_geometry->height,
        .border_width = 0,
        .override_redirect = 0,
    };

    xcb_send_event(wm.conn, 0, window->client, XCB_EVENT_MASK_STRUCTURE_NOTIFY, (const char *)&conf_event);

    free(coords);
    free(client_geometry);
}

void handle_expose(xcb_expose_event_t *event)
{
    if (event->count > 0)
    {
        // в очереди ещё есть expose на это окно. Ждём последний
        return;
    }

    window_t *window = window_find_by_frame(event->window);
    if (!window)
    {
        // это не фрейм, пропускаем
        return;
    }

    if (!(window->support_decor))
    {
        // это недекорируемый тип окна
        return;
    }

    int16_t x = window->current.width - BTN_DIAMETER - BTN_OFFSET_X;

    xcb_rectangle_t bg = {0, 0, window->current.width, HEADER_HEIGHT};
    xcb_poly_fill_rectangle(wm.conn, window->frame, wm.visual.gc_bg, 1, &bg);

    visual_draw_circle(window->frame, wm.visual.gc_btn_close, x, BTN_OFFSET_Y, BTN_DIAMETER);
    if (window->support_minimize)
    {
        visual_draw_circle(window->frame, wm.visual.gc_btn_min, x - BTN_DIAMETER - BTN_OFFSET_X, BTN_OFFSET_Y, BTN_DIAMETER);
    }
    if (window->support_maximize)
    {
        visual_draw_circle(window->frame, wm.visual.gc_btn_max, x - 2 * (BTN_DIAMETER + BTN_OFFSET_X), BTN_OFFSET_Y, BTN_DIAMETER);
    }
}

void handle_destroy_notify(xcb_destroy_notify_event_t *event)
{
    window_t *window = window_find_by_client(event->window);
    if (!window) {return;}

    window_delete(window);

    update_windows_list();

    if (wm.active_window == event->window)
    {
        set_active_window((xcb_window_t)0);
    }
}

void handle_unmap_notify(xcb_unmap_notify_event_t *event)
{
    // event -- окно-родитель. Если родитель==рут, это либо фрейм, либо чужое окно, либо наше окно при репаренте во фрейм -- игнорируем
    if (event->event == wm.root) {return;}

    window_t *window = window_find_by_client(event->window);
    if (!window) {return;}

    window_unmap(window);

    set_window_state(event->window, IconicState);
}

void handle_enter_notify(xcb_enter_notify_event_t *event)
{
    window_t *window = window_find_by_frame(event->event);
    if (!window) {return;}

    #if RAISE_ON_HOVER
        // окно наверх
        if (window->stack == STACK_NORMAL)
        {
            const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
            xcb_configure_window(wm.conn, window->frame, XCB_CONFIG_WINDOW_STACK_MODE, stack);
        }
    #endif

    // фокус
    xcb_set_input_focus(wm.conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);

    set_active_window(window->client);
}

void handle_motion_notify(xcb_motion_notify_event_t *event)
{
    if (wm.move.window || wm.resize.window)
    {
        wm.pending_motion = true;
        wm.pending_x = event->root_x;
        wm.pending_y = event->root_y;
        return;
    }

    window_t *window = window_find_by_frame(event->event);

    if (!window) {return;}

    const int16_t x_close = window->current.width - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_min = x_close - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_max = x_min - BTN_DIAMETER - BTN_OFFSET_X;

    if (window->support_decor && (event->event_y < HEADER_HEIGHT) && ((event->event_x >= x_close && event->event_x <= x_close + BTN_DIAMETER) ||
                                                (window->support_maximize && (event->event_x >= x_max && event->event_x <= x_max + BTN_DIAMETER)) ||
                                                (window->support_minimize && (event->event_x >= x_min && event->event_x <= x_min + BTN_DIAMETER))))
    {
        if (window->cursor_type != HAND)
        {
            uint32_t new_cursor = wm.visual.cursor_hand;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = HAND;
        }
    }
    else if (window->support_resize && (event->event_x > (window->current.width - BORDER_WIDTH)) && (event->event_y < (window->current.height - BORDER_WIDTH)) \
                && (event->event_y >= HEADER_HEIGHT))
    {
        if (window->cursor_type != RESIZE_RIGHT)
        {
            uint32_t new_cursor = wm.visual.cursor_rr;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_RIGHT;
        }
    }
    else if (window->support_resize && (event->event_x < (BORDER_WIDTH)) && (event->event_y < (window->current.height - BORDER_WIDTH)) && \
                (event->event_y >= HEADER_HEIGHT))
    {
        if (window->cursor_type != RESIZE_LEFT)
        {
            uint32_t new_cursor = wm.visual.cursor_rl;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_LEFT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)) && (event->event_x > (window->current.width - BORDER_WIDTH)))
    {
        if (window->cursor_type != RESIZE_DOWN_RIGHT)
        {
            uint32_t new_cursor = wm.visual.cursor_rdr;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN_RIGHT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)) && (event->event_x < BORDER_WIDTH))
    {
        if (window->cursor_type != RESIZE_DOWN_LEFT)
        {
            uint32_t new_cursor = wm.visual.cursor_rdl;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN_LEFT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)))
    {
        if (window->cursor_type != RESIZE_DOWN)
        {
            uint32_t new_cursor = wm.visual.cursor_rd;
            xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN;
        }
    }
    else if (window->cursor_type != STD)
    {
        uint32_t new_cursor = wm.visual.cursor_std;
        xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
        window->cursor_type = STD;
    }
}

void handle_leave_notify(xcb_leave_notify_event_t *event)
{
    window_t *window = window_find_by_frame(event->event);

    if (!window || window->cursor_type == STD) {return;}

    uint32_t new_cursor = wm.visual.cursor_std;
    xcb_change_window_attributes(wm.conn, window->frame, XCB_CW_CURSOR, &new_cursor);
    window->cursor_type = STD;
}

void handle_button_press(xcb_button_press_event_t *event)
{
    window_t *window = window_find_by_frame(event->event);
    if (!window) {return;}

    if (window->support_active)
    {
        set_active_window(window->client);
    }

    if (window->stack == STACK_NORMAL)
    {
        window_up(window);
        xcb_set_input_focus(wm.conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
    }

    if (event->detail != 1) {return;}

    // ресайз
    if (window->support_resize && event->event_y >= HEADER_HEIGHT)
    {
        if (event->event_y <= (window->current.height - BORDER_WIDTH))
        {
            if (event->event_x <= BORDER_WIDTH) {wm.resize.type = LEFT;}
            else if (event->event_x >= (window->current.width - BORDER_WIDTH)) {wm.resize.type = RIGHT;}
            else {return;} // это в области клиента, не начинаем ресайз
        }
        else
        {
            if (event->event_x <= BORDER_WIDTH) {wm.resize.type = DOWN_LEFT;}
            else if (event->event_x >= (window->current.width - BORDER_WIDTH)) {wm.resize.type = DOWN_RIGHT;}
            else {wm.resize.type = DOWN;}
        }

        xcb_grab_pointer_cookie_t resize_grab_cookie = xcb_grab_pointer(wm.conn, 0, window->frame, XCB_EVENT_MASK_BUTTON_RELEASE | \
                                                                XCB_EVENT_MASK_POINTER_MOTION, XCB_GRAB_MODE_ASYNC, \
                                                                XCB_GRAB_MODE_ASYNC, XCB_NONE, XCB_NONE, XCB_CURRENT_TIME);
        xcb_grab_pointer_reply_t *resize_grab = xcb_grab_pointer_reply(wm.conn, resize_grab_cookie, NULL);
        if (!resize_grab || resize_grab->status != XCB_GRAB_STATUS_SUCCESS)
        {
            free(resize_grab);
            return; // ресайз отменяем
        }

        wm.resize.window = window;
        wm.resize.pos_x = event->root_x;
        wm.resize.pos_y = event->root_y;

        free(resize_grab);
        return;
    }

    const int16_t x_close = window->current.width - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_min = x_close - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_max = x_min - BTN_DIAMETER - BTN_OFFSET_X;

    // close
    if (event->event_x >= x_close && event->event_x <= x_close + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        window_delete(window);
        return;
    }
    // minimize
    else if (window->support_minimize && event->event_x >= x_min && event->event_x <= x_min + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        set_window_state(window->client, IconicState);
        window_unmap(window);

        set_active_window((xcb_window_t)0);

        update_windows_list();

        xcb_atom_t states_array[] = {wm.atoms.net_wm_state_hidden};
        xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);

        return;
    }
    // maximize
    else if (window->support_maximize && event->event_x >= x_max && event->event_x <= x_max + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        if (!window->maximized)
        {
            // окно не максимизировано, максимизируем
            window_maximize(window);
            return;
        }
        else
        {
            // окно максимизировано, восстанавливаем
            window_restore(window);
            return;
        }
    }
    // перетаскивание
    else if (window->support_move)
    {
        xcb_grab_pointer_cookie_t grab_cookie = xcb_grab_pointer(wm.conn, 0, window->frame, XCB_EVENT_MASK_BUTTON_RELEASE | \
                                                                XCB_EVENT_MASK_POINTER_MOTION, XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC, \
                                                                XCB_NONE, XCB_NONE, XCB_CURRENT_TIME);
        xcb_grab_pointer_reply_t *grab = xcb_grab_pointer_reply(wm.conn, grab_cookie, NULL);
        if (!grab || grab->status != XCB_GRAB_STATUS_SUCCESS)
        {
            free(grab);
            return; // перетаскивание отменяем
        }

        wm.move.offset_x = event->root_x - window->current.x;
        wm.move.offset_y = event->root_y - window->current.y;
        wm.move.window = window;

        free(grab);

        return;
    }
}

void handle_button_release()
{
    window_apply_pending_motion();

    if (wm.move.window)
    {
        xcb_ungrab_pointer(wm.conn, XCB_CURRENT_TIME);
        wm.move.window = NULL;
    }
    if (wm.resize.window)
    {
        xcb_ungrab_pointer(wm.conn, XCB_CURRENT_TIME);
        wm.resize.window = NULL;
    }
}

void handle_client_message(xcb_client_message_event_t *msg)
{
    window_t *window = window_find_by_client(msg->window);
    if (!window) {return;}

    if (msg->type == wm.atoms.net_close_window)
    {
        if (window->support_wm_delete_window)
        {
            xcb_client_message_event_t msg2client = {
                .response_type = XCB_CLIENT_MESSAGE,
                .format = 32,
                .window = window->client,
                .type = wm.atoms.wm_protocols,
                .data = {.data32 = {wm.atoms.wm_delete_window, XCB_CURRENT_TIME}}
            };

            xcb_send_event(wm.conn, 0, window->client, XCB_EVENT_MASK_NO_EVENT, (const char *)&msg2client);
        }
        else {window_delete(window);}
    }
    else if (msg->type == wm.atoms.net_active_window)
    {
        if (window->frame != XCB_NONE)
        {
            window_map(window);
            set_window_state(window->client, NormalState);
            xcb_delete_property(wm.conn, window->client, wm.atoms.net_wm_state);
            if (window->maximized)
            {
                xcb_atom_t states_array[] = {wm.atoms.net_wm_state_maximized_vert, wm.atoms.net_wm_state_maximized_horz};
                xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 2, states_array);
            }

            // поднимаем наверх, если надо
            if (window->stack == STACK_NORMAL)
            {
                window_up(window);
            }

            // фокус даём
            xcb_set_input_focus(wm.conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);

            set_active_window(window->client);
        }
    }
    else if (msg->type == wm.atoms.wm_change_state)
    {
        if (msg->format != 32) {return;}

        set_window_state(window->client, (wm_state_t)msg->data.data32[0]);

        if (window->frame != XCB_NONE)
        {
            if (msg->data.data32[0] == IconicState)
            {
                window_unmap(window);
                xcb_atom_t states_array[] = {wm.atoms.net_wm_state_hidden};
                xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);
            }
            else if (msg->data.data32[0] == NormalState) {window_map(window);}
        }
    }
    else if (msg->type == wm.atoms.net_wm_state)
    {
        if (msg->format != 32) {return;}

        bool is_max = ((msg->data.data32[1] == wm.atoms.net_wm_state_maximized_horz) ||
                (msg->data.data32[1] == wm.atoms.net_wm_state_maximized_vert) ||
                (msg->data.data32[2] == wm.atoms.net_wm_state_maximized_horz) ||
                (msg->data.data32[2] == wm.atoms.net_wm_state_maximized_vert));
        bool is_fs = (msg->data.data32[1] == wm.atoms.net_wm_state_fullscreen || msg->data.data32[2] == wm.atoms.net_wm_state_fullscreen);


        if (msg->data.data32[0] == 1/*1=ADD*/ && is_fs)
        {
            window_maximize(window);
            xcb_atom_t states_array[] = {wm.atoms.net_wm_state_maximized_horz, wm.atoms.net_wm_state_maximized_vert, wm.atoms.net_wm_state_fullscreen};
            xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 3, states_array);
        }
        else if (msg->data.data32[0] == 1/*1=ADD*/ && is_max)
        {
            window_maximize(window);
        }
        else if (msg->data.data32[0] == 0/*0=REMOVE*/ && (is_max || is_fs))
        {
            window_restore(window);
        }
        else if (msg->data.data32[0] == 2/*2=TOGGLE*/ && (is_max || is_fs))
        {
            if (window->maximized)
            {
                window_restore(window);
            }
            else
            {
                window_maximize(window);
                if (is_fs)
                {
                    xcb_atom_t states_array[] = {wm.atoms.net_wm_state_maximized_horz, wm.atoms.net_wm_state_maximized_vert, wm.atoms.net_wm_state_fullscreen};
                    xcb_change_property(wm.conn, XCB_PROP_MODE_REPLACE, window->client, wm.atoms.net_wm_state, XCB_ATOM_ATOM, 32, 3, states_array);
                }
            }
        }
    }
}

void handle_property_notify(xcb_property_notify_event_t *event)
{
    if (event->atom == wm.atoms.net_wm_strut_partial)
    {
        read_struts(event->window);
        update_workarea();
    }
}
