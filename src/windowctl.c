#include "windowctl.h"

typedef struct
{
    int width;
    int height;
    int x;
    int y;
} rect_t;

typedef enum
{
    STACK_UP,
    STACK_NORMAL,
    STACK_DOWN
} stack_mode_t;

typedef enum
{
    NO,
    STD,
    HAND,
    RESIZE_RIGHT,
    RESIZE_LEFT,
    RESIZE_DOWN,
    RESIZE_DOWN_RIGHT,
    RESIZE_DOWN_LEFT
} cursor_type_t;

typedef struct window_struct
{
    xcb_window_t client;
    xcb_window_t frame;
    bool maximized;
    bool active;
    rect_t current;
    rect_t saved;
    stack_mode_t stack;
    cursor_type_t cursor_type;
    bool support_wm_delete_window;
    bool support_decor;
    bool support_active;
    bool support_maximize;
    bool support_minimize;
    bool support_resize;
    bool support_move;
    struct window_struct *next;
} window_t;

typedef enum
{
    RIGHT,
    LEFT,
    DOWN,
    DOWN_RIGHT,
    DOWN_LEFT,
    NONE
} ResizeEnum;

typedef struct
{
    window_t *window;
    int16_t offset_x;
    int16_t offset_y;
} MoveStruct;

typedef struct
{
    window_t *window;
    int pos_x;
    int pos_y;
    ResizeEnum type;
} ResizeStruct;


static window_t *ptr = NULL;
static ResizeStruct resize = {
    .window = NULL,
    .pos_x = 0,
    .pos_y = 0,
    .type = NONE
};
static MoveStruct move = {
    .window = NULL,
    .offset_x = 0,
    .offset_y = 0
};
static uint32_t strut_left = 0;
static uint32_t strut_right = 0;
static uint32_t strut_top = 0;
static uint32_t strut_bottom = 0;
static bool pending_motion = false;
static int16_t pending_x = 0;
static int16_t pending_y = 0;


static inline window_t *find_by_window_id(xcb_window_t client)
{
    for (window_t *w = ptr; w; w=w->next)
    {
        if (w->client == client) return w;
    }

    return NULL;
}

static inline window_t *find_by_frame_id(xcb_window_t frame)
{
    for (window_t *w = ptr; w; w=w->next)
    {
        if (w->frame == frame) return w;
    }

    return NULL;
}

static inline void update_cursor(xcb_connection_t *conn, xcb_motion_notify_event_t *event)
{
    window_t *window = find_by_frame_id(event->event);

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
            uint32_t new_cursor = cursor_hand;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = HAND;
        }
    }
    else if (window->support_resize && (event->event_x > (window->current.width - BORDER_WIDTH)) && (event->event_y < (window->current.height - BORDER_WIDTH)) \
                && (event->event_y >= HEADER_HEIGHT))
    {
        if (window->cursor_type != RESIZE_RIGHT)
        {
            uint32_t new_cursor = cursor_rr;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_RIGHT;
        }
    }
    else if (window->support_resize && (event->event_x < (BORDER_WIDTH)) && (event->event_y < (window->current.height - BORDER_WIDTH)) && \
                (event->event_y >= HEADER_HEIGHT))
    {
        if (window->cursor_type != RESIZE_LEFT)
        {
            uint32_t new_cursor = cursor_rl;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_LEFT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)) && (event->event_x > (window->current.width - BORDER_WIDTH)))
    {
        if (window->cursor_type != RESIZE_DOWN_RIGHT)
        {
            uint32_t new_cursor = cursor_rdr;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN_RIGHT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)) && (event->event_x < BORDER_WIDTH))
    {
        if (window->cursor_type != RESIZE_DOWN_LEFT)
        {
            uint32_t new_cursor = cursor_rdl;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN_LEFT;
        }
    }
    else if (window->support_resize && (event->event_y >= (window->current.height - BORDER_WIDTH)))
    {
        if (window->cursor_type != RESIZE_DOWN)
        {
            uint32_t new_cursor = cursor_rd;
            xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
            window->cursor_type = RESIZE_DOWN;
        }
    }
    else if (window->cursor_type != STD)
    {
        uint32_t new_cursor = cursor_std;
        xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
        window->cursor_type = STD;
    }
}

static inline void close_client(xcb_connection_t *conn, xcb_window_t window)
{
    xcb_client_message_event_t msg = {
		.response_type = XCB_CLIENT_MESSAGE,
	    .format = 32,
	    .window = window,
	    .type = atom_wm_protocols,
	    .data = {.data32 = {atom_wm_delete_window, XCB_CURRENT_TIME}}
	};

	xcb_send_event(conn, 0, window, XCB_EVENT_MASK_NO_EVENT, (const char *)&msg);
}

static inline void window_maximize(xcb_connection_t *conn, window_t *window, xcb_screen_t *screen)
{
    if (window->maximized) return;

    window->maximized = true;
    window->saved.x = window->current.x;
    window->saved.y = window->current.y;
    window->saved.width = window->current.width;
    window->saved.height = window->current.height;

    window->current.x = 0;
    window->current.y = 0;
    window->current.width = screen->width_in_pixels;
    window->current.height = screen->height_in_pixels;

    int w = screen->width_in_pixels  - strut_left - strut_right;
    int h = screen->height_in_pixels - strut_top  - strut_bottom;

    uint32_t vals_frame[] = {strut_left, strut_top, w, h};
    xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals_frame);

    uint32_t vals_window[] = {BORDER_WIDTH, HEADER_HEIGHT, w - 2 * BORDER_WIDTH, h - HEADER_HEIGHT - BORDER_WIDTH};
    xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals_window);

    xcb_atom_t states_array[] = {atom_net_wm_state_maximized_horz, atom_net_wm_state_maximized_vert};
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 2, states_array);
}

static inline void window_restore(xcb_connection_t *conn, window_t *window)
{
    if (!(window->maximized)) return;

    window->maximized = false;
    window->current.x = window->saved.x;
    window->current.y = window->saved.y;
    window->current.width = window->saved.width;
    window->current.height = window->saved.height;

    uint32_t vals_window[] = {BORDER_WIDTH, HEADER_HEIGHT, window->saved.width - 2 * BORDER_WIDTH,
                                window->saved.height - HEADER_HEIGHT - BORDER_WIDTH};
    xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | \
                            XCB_CONFIG_WINDOW_HEIGHT, vals_window);

    uint32_t vals_frame[] = {window->saved.x, window->saved.y, window->saved.width, window->saved.height};
    xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y | XCB_CONFIG_WINDOW_WIDTH | \
                            XCB_CONFIG_WINDOW_HEIGHT, vals_frame);

    xcb_delete_property(conn, window->client, atom_net_wm_state);
}

void window_apply_pending_motion(xcb_connection_t *conn)
{
    if (!pending_motion) return;
    pending_motion = false;

    if (move.window)
    {
        window_t *w = move.window;

        if (w->maximized)
        {
            w->maximized = false;
            xcb_delete_property(conn, w->client, atom_net_wm_state);
        }

        w->current.x = pending_x - move.offset_x;
        w->current.y = pending_y - move.offset_y;

        uint32_t mvals[] = {w->current.x, w->current.y};
        xcb_configure_window(conn, w->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y, mvals);
    }
    else if (resize.window)
    {
        window_t *window = resize.window;
        switch (resize.type)
        {
            case RIGHT:
                int x_change_right = pending_x - resize.pos_x;
                if (!x_change_right) break;

                resize.pos_x = pending_x;

                if ((window->current.width + x_change_right) >= MIN_WINDOW_X)
                {
                    window->current.width += x_change_right;

                    uint32_t new_vals_frame[] = {window->current.width};
                    xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_WIDTH, new_vals_frame);
                    uint32_t new_vals[] = {window->current.width - 2 * BORDER_WIDTH};
                    xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_WIDTH, new_vals);
                }
                            
                break;
                            
            case LEFT:
                int x_change_left = pending_x - resize.pos_x;
                if (!x_change_left) {break;}

                resize.pos_x = pending_x;

                if ((window->current.width - x_change_left) >= MIN_WINDOW_X)
                {
                    window->current.x += x_change_left;
                    window->current.width -= x_change_left;

                    uint32_t new_vals_frame[] = {window->current.x, window->current.width};
                    xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_WIDTH, new_vals_frame);
                    uint32_t new_vals[] = {window->current.width - 2 * BORDER_WIDTH};
                    xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_WIDTH, new_vals);
                }
                break;
                            
            case DOWN:
                int y_change = pending_y - resize.pos_y;
                if (!y_change) {break;}

                resize.pos_y = pending_y;
                            
                if ((window->current.height + y_change) >= MIN_WINDOW_Y)
                {
                    window->current.height += y_change;

                    uint32_t new_vals_frame[] = {window->current.height};
                    xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame);
                    uint32_t new_vals[] = {window->current.height - BORDER_WIDTH - HEADER_HEIGHT};
                    xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_HEIGHT, new_vals);
                }
                break;
                            
            case DOWN_LEFT:
                int y_change_left = pending_y - resize.pos_y;
                int x_change_down_left = pending_x - resize.pos_x;
                if (!x_change_down_left && !y_change_left) {break;}

                resize.pos_x = pending_x;
                resize.pos_y = pending_y;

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
                xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame_dl);
                uint32_t new_vals_dl[] = {window->current.width - 2 * BORDER_WIDTH, window->current.height - BORDER_WIDTH - HEADER_HEIGHT};
                xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_dl);

                break;
                            
            case DOWN_RIGHT:
                int y_change_right = pending_y - resize.pos_y;
                int x_change_down_right = pending_x - resize.pos_x;
                if (!x_change_down_right && !y_change_right) break;

                resize.pos_x = pending_x;
                resize.pos_y = pending_y;

                if ((window->current.height + y_change_right) >= MIN_WINDOW_Y)
                {
                    window->current.height += y_change_right;
                }

                if ((window->current.width + x_change_down_right) >= MIN_WINDOW_X)
                {
                    window->current.width += x_change_down_right;
                }

                uint32_t new_vals_frame_dr[] = {window->current.width, window->current.height};
                xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_frame_dr);
                uint32_t new_vals_dr[] = {window->current.width - 2 * BORDER_WIDTH, window->current.height - HEADER_HEIGHT - BORDER_WIDTH};
                xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_vals_dr);

                break;

            default:
                break;
        }
    }
}

void window_create(xcb_connection_t *conn, xcb_window_t client, xcb_screen_t *screen)
{
    window_t *obj = malloc(sizeof(window_t));
    if (!obj)
    {
        wm_log(ERROR, "Не удалось выделить память.");
        wm_exit(conn, 1);
    }

    xcb_atom_t client_type = atom_net_wm_window_type_normal;
    xcb_get_property_cookie_t type_cookie = xcb_get_property(conn, 0, client, atom_net_wm_window_type, XCB_ATOM_ATOM, 0, 1000);
    xcb_get_property_reply_t *type_reply = xcb_get_property_reply(conn, type_cookie, NULL);
    if (type_reply && type_reply->type == XCB_ATOM_ATOM && type_reply->format == 32 && type_reply->value_len > 0)
    {
        xcb_atom_t *types = (xcb_atom_t *)xcb_get_property_value(type_reply);

        for (uint32_t i = 0; i < type_reply->value_len; i++)
        {
            if (types[i] == atom_net_wm_window_type_desktop ||
                types[i] == atom_net_wm_window_type_dock ||
                types[i] == atom_net_wm_window_type_toolbar ||
                types[i] == atom_net_wm_window_type_menu ||
                types[i] == atom_net_wm_window_type_utility ||
                types[i] == atom_net_wm_window_type_splash ||
                types[i] == atom_net_wm_window_type_dialog ||
                types[i] == atom_net_wm_window_type_normal)
            {
                client_type = types[i];
                break;
            }
        }
    }
    free(type_reply);

    if (client_type == atom_net_wm_window_type_desktop)
    {
        obj->support_decor = false;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = false;
        obj->support_resize = false;
        obj->support_move = false;
        obj->stack = STACK_DOWN;
    }
    else if (client_type == atom_net_wm_window_type_dialog)
    {
        obj->support_decor = true;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = true;
        obj->support_resize = false;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }
    else if (client_type == atom_net_wm_window_type_dock)
    {
        obj->support_decor = false;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = false;
        obj->support_resize = false;
        obj->support_move = false;
        obj->stack = STACK_UP;
    }
    else if (client_type == atom_net_wm_window_type_menu)
    {
        obj->support_decor = true;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = true;
        obj->support_resize = false;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }
    else if (client_type == atom_net_wm_window_type_normal)
    {
        obj->support_decor = true;
        obj->support_maximize = true;
        obj->support_minimize = true;
        obj->support_active = true;
        obj->support_resize = true;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }
    else if (client_type == atom_net_wm_window_type_splash)
    {
        obj->support_decor = false;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = true;
        obj->support_resize = false;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }
    else if (client_type == atom_net_wm_window_type_toolbar)
    {
        obj->support_decor = true;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = true;
        obj->support_resize = false;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }
    else if (client_type == atom_net_wm_window_type_utility)
    {
        obj->support_decor = true;
        obj->support_maximize = false;
        obj->support_minimize = false;
        obj->support_active = true;
        obj->support_resize = false;
        obj->support_move = true;
        obj->stack = STACK_NORMAL;
    }


    // проверка поддержки WM_DELETE_WINDOW
    obj->support_wm_delete_window = false;
    xcb_get_property_cookie_t cookie = xcb_get_property(conn, 0, client, atom_wm_protocols, XCB_ATOM_ATOM, 0, 1000);
    xcb_get_property_reply_t *reply = xcb_get_property_reply(conn, cookie, NULL);
    if (reply && reply->type == XCB_ATOM_ATOM && reply->format == 32 && reply->value_len > 0)
    {
        xcb_atom_t *protocols = (xcb_atom_t *)xcb_get_property_value(reply);
        int count = xcb_get_property_value_length(reply) / (int)sizeof(xcb_atom_t);

        for (int i = 0; i < count; i++)
        {
            if (protocols[i] == atom_wm_delete_window)
            {
                obj->support_wm_delete_window = true;
                break;
            }
        }
    }
    free(reply);

    xcb_get_geometry_cookie_t window_geometry_cookie = xcb_get_geometry(conn, client);
    xcb_get_geometry_reply_t *window_geometry = xcb_get_geometry_reply(conn, window_geometry_cookie, NULL);
    if (!window_geometry)
    {
        wm_log(ERROR, "Ошибка при запросе геометрии окна %u. Возможно, окно закрылось.", client);
        free(obj);
        return;
    }

    if (obj->support_decor)
    {
        // создаём фрейм
        obj->frame = xcb_generate_id(conn);
        const uint32_t mask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
        const uint32_t values[] = {
            color_bg->pixel,
            XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_BUTTON_PRESS | \
            XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_ENTER_WINDOW | XCB_EVENT_MASK_LEAVE_WINDOW };

        xcb_void_cookie_t create_frame_cookie = xcb_create_window_checked(conn, XCB_COPY_FROM_PARENT, obj->frame, screen->root, window_geometry->x, window_geometry->y, \
                                                                        window_geometry->width + 2 * BORDER_WIDTH, \
                                                                        window_geometry->height + HEADER_HEIGHT + BORDER_WIDTH, 0, \
                                                                        XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual, mask, values);
        xcb_generic_error_t *error = xcb_request_check(conn, create_frame_cookie);
        if (error)
        {
            wm_log(ERROR, "Не удалось создать фрейм.");
            free(window_geometry);
            free(error);
            wm_exit(conn, 1);
        }
    }
    else {obj->frame = XCB_NONE;}

    obj->client = client;
    obj->current.width = window_geometry->width + 2 * BORDER_WIDTH;
    obj->current.height = window_geometry->height + HEADER_HEIGHT + BORDER_WIDTH;
    obj->current.x = window_geometry->x;
    obj->current.y = window_geometry->y;
    obj->saved.width = obj->current.width;
    obj->saved.height = obj->current.height;
    obj->saved.x = obj->current.x;
    obj->saved.y = obj->current.y;
    obj->maximized = false;
    obj->active = false;

    if (ptr) {obj->next = ptr;}
    else {obj->next = NULL;}

    ptr = obj;

    if (obj->support_decor)
    {
        xcb_void_cookie_t reparent_cookie = xcb_reparent_window_checked(conn, obj->client, obj->frame, BORDER_WIDTH, HEADER_HEIGHT);
        xcb_generic_error_t *reparent_err = xcb_request_check(conn, reparent_cookie);
        if (reparent_err)
        {
            wm_log(ERROR, "Reparent error: %d", reparent_err->error_code);
            free(reparent_err);
            free(window_geometry);
            xcb_destroy_window(conn, obj->frame);
            wm_exit(conn, 1);
        }
    }

    // настройка
    const uint32_t zero = 0;
    xcb_configure_window(conn, obj->client, XCB_CONFIG_WINDOW_BORDER_WIDTH, &zero);
    window_set_wm_state(conn, obj->client, NormalState);
    xcb_change_window_attributes(conn, obj->client, XCB_CW_EVENT_MASK, &(uint32_t){XCB_EVENT_MASK_PROPERTY_CHANGE});

    window_read_struts(conn, client);
    window_update_workarea(conn, screen->root, screen);

    free(window_geometry);
}

void window_map(xcb_connection_t *conn, xcb_window_t w, xcb_window_t root, xcb_window_t *active_window)
{
    window_t *window = find_by_window_id(w);
    if (!window)
    {
        window = find_by_frame_id(w);
        if (!window)
        {
            wm_log(ERROR, "Ошибка при попытке замапить окно: окно не найдено.");
            return;
        }
    }

    if (window->support_decor)
    {
        xcb_void_cookie_t map_cookie1 = xcb_map_window_checked(conn, window->frame);
        xcb_generic_error_t *e1 = xcb_request_check(conn, map_cookie1);
        if (e1) {wm_log(ERROR, "MapWindow(frame) error=%u", e1->error_code);free(e1);}
    }

    xcb_void_cookie_t map_cookie2 = xcb_map_window_checked(conn, window->client);
    xcb_generic_error_t *e2 = xcb_request_check(conn, map_cookie2);
    if (e2) {wm_log(ERROR, "MapWindow(client) error=%u", e2->error_code);free(e2);}

    if (window->stack == STACK_UP)
    {
        const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
        xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_STACK_MODE, stack);
    }
    else if (window->stack == STACK_DOWN)
    {
        const uint32_t stack[] = {XCB_STACK_MODE_BELOW};
        xcb_configure_window(conn, window->client, XCB_CONFIG_WINDOW_STACK_MODE, stack);
    }

    if (window->support_active)
    {
        xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
        window_set_active(conn, root, window->client, active_window);
    }
}

void window_list_update(xcb_connection_t *conn, xcb_window_t root)
{
    window_t *tmp_ptr = ptr;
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

    tmp_ptr = ptr;

    if (count == 0)
    {
        xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_client_list, XCB_ATOM_WINDOW, 32, 0, NULL);
        xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_client_list_stacking, XCB_ATOM_WINDOW, 32, 0, NULL);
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

	xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_client_list, XCB_ATOM_WINDOW, 32, count, data);
	xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_client_list_stacking, XCB_ATOM_WINDOW, 32, count, data);
}

void window_set_active(xcb_connection_t *conn, xcb_window_t root, xcb_window_t window, xcb_window_t *active_window)
{
	*active_window = window;

    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_active_window, XCB_ATOM_WINDOW, 32, 1, active_window);
}

void window_configure(xcb_connection_t *conn, xcb_window_t client, xcb_window_t root, uint32_t width, uint32_t height, uint32_t x, uint32_t y, uint32_t vmask)
{
    window_t *window = find_by_window_id(client);
    wm_log(INFO, "Получен ConfigureRequest для окна %u.", client);

    if (!window)
    {
        // это настройка до мапа

        uint32_t values[7];
        int n = 0;
        uint16_t mask = 0;

        if (vmask & XCB_CONFIG_WINDOW_X)
        {
            values[n++] = x;
            mask |= XCB_CONFIG_WINDOW_X;
        }
        if (vmask & XCB_CONFIG_WINDOW_Y)
        {
            values[n++] = y;
            mask |= XCB_CONFIG_WINDOW_Y;
        }
        if (vmask & XCB_CONFIG_WINDOW_WIDTH)
        {
            values[n++] = width;
            mask |= XCB_CONFIG_WINDOW_WIDTH;
        }
        if (vmask & XCB_CONFIG_WINDOW_HEIGHT)
        {
            values[n++] = height;
            mask |= XCB_CONFIG_WINDOW_HEIGHT;
        }

        xcb_configure_window(conn, client, mask, values);
        return;
    }

    if (!(window->support_decor)) {return;}

    if (window->maximized)
    {
        // параметры максимизированного окна не меняем
        return;
    }

    uint32_t vals[2];
    uint16_t cfg_mask = 0;
    int n = 0;
    if (vmask & XCB_CONFIG_WINDOW_WIDTH)  {vals[n++] = width; cfg_mask |= XCB_CONFIG_WINDOW_WIDTH;}
    if (vmask & XCB_CONFIG_WINDOW_HEIGHT) {vals[n++] = height; cfg_mask |= XCB_CONFIG_WINDOW_HEIGHT;}
    if (cfg_mask) xcb_configure_window(conn, window->client, cfg_mask, vals);

    xcb_get_geometry_cookie_t window_geometry_cookie = xcb_get_geometry(conn, window->client);
    xcb_get_geometry_reply_t *window_geometry = xcb_get_geometry_reply(conn, window_geometry_cookie, NULL);
    if (!window_geometry)
    {
        wm_log(ERROR, "Не удалось получить геометрию клиента.");
        return;
    }

    if (vmask & (XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT))
    {
        uint32_t new_size[2] = {
            window_geometry->width  + 2 * BORDER_WIDTH,
            window_geometry->height + HEADER_HEIGHT + BORDER_WIDTH
            };
        xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, new_size);
    }

    xcb_translate_coordinates_cookie_t coords_cookie = xcb_translate_coordinates(conn, window->client, root, 0, 0);
    xcb_translate_coordinates_reply_t *coords = xcb_translate_coordinates_reply(conn, coords_cookie, NULL);
    if (!coords)
    {
        wm_log(ERROR, "Не удалось получить координаты клиента.");
        return;
    }

    xcb_configure_notify_event_t conf_event = {
        .response_type = XCB_CONFIGURE_NOTIFY,
        .event = window->client,
        .window = window->client,
        .above_sibling = XCB_NONE,
        .x = coords->dst_x,
        .y = coords->dst_y,
        .width = window_geometry->width,
        .height = window_geometry->height,
        .border_width = 0,
        .override_redirect = 0,
    };

    xcb_send_event(conn, 0, window->client, XCB_EVENT_MASK_STRUCTURE_NOTIFY, (const char *)&conf_event);

    window->current.width = window_geometry->width + 2 * BORDER_WIDTH;
    window->current.height = window_geometry->height + HEADER_HEIGHT + BORDER_WIDTH;


    free(coords);
    free(window_geometry);
}

void window_draw_frame(xcb_connection_t *conn, xcb_window_t frame)
{
    window_t *window = find_by_frame_id(frame);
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
    xcb_poly_fill_rectangle(conn, window->frame, gc_bg, 1, &bg);

    draw_circle(conn, window->frame, gc_btn_close, x, BTN_OFFSET_Y, BTN_DIAMETER);
    if (window->support_minimize) draw_circle(conn, window->frame, gc_btn_min, x - BTN_DIAMETER - BTN_OFFSET_X, BTN_OFFSET_Y, BTN_DIAMETER);
    if (window->support_maximize) draw_circle(conn, window->frame, gc_btn_max, x - 2 * (BTN_DIAMETER + BTN_OFFSET_X), BTN_OFFSET_Y, BTN_DIAMETER);
}

void window_read_struts(xcb_connection_t *conn, xcb_window_t client)
{
    xcb_get_property_cookie_t cookie = xcb_get_property(conn, 0, client, atom_net_wm_strut_partial, XCB_ATOM_CARDINAL, 0, 12);
    xcb_get_property_reply_t *reply = xcb_get_property_reply(conn, cookie, NULL);
    if (reply && reply->type == XCB_ATOM_CARDINAL && reply->format == 32 && reply->value_len == 12)
    {
        uint32_t *s = (uint32_t *)xcb_get_property_value(reply);
        strut_left   = s[0];
        strut_right  = s[1];
        strut_top    = s[2];
        strut_bottom = s[3];
    }
    free(reply);
}

void window_handle_click(xcb_connection_t *conn, xcb_button_press_event_t *event, xcb_window_t root, xcb_window_t *active_window, xcb_screen_t *screen)
{
    window_t *window = find_by_frame_id(event->event);
    if (!window) {return;}

    if (window->support_active) {window_set_active(conn, root, window->client, active_window);}

    if (window->stack == STACK_NORMAL)
    {
        const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
        xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_STACK_MODE, stack);
        xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
    }

    if (event->detail != 1) {return;}

    if (window->support_resize && event->event_y >= HEADER_HEIGHT)
    {
        // ресайз
        if (event->event_y <= (window->current.height - BORDER_WIDTH))
        {
            if (event->event_x <= BORDER_WIDTH) {resize.type = LEFT;}
            else if (event->event_x >= (window->current.width - BORDER_WIDTH)) {resize.type = RIGHT;}
            else {xcb_flush(conn); return;} // это в области клиента, не начинаем ресайз
        }
        else
        {
            if (event->event_x <= BORDER_WIDTH) {resize.type = DOWN_LEFT;}
            else if (event->event_x >= (window->current.width - BORDER_WIDTH)) {resize.type = DOWN_RIGHT;}
            else {resize.type = DOWN;}
        }

        xcb_grab_pointer_cookie_t resize_grab_cookie = xcb_grab_pointer(conn, 0, window->frame, XCB_EVENT_MASK_BUTTON_RELEASE | \
                                                                XCB_EVENT_MASK_POINTER_MOTION, XCB_GRAB_MODE_ASYNC, \
                                                                XCB_GRAB_MODE_ASYNC, XCB_NONE, XCB_NONE, XCB_CURRENT_TIME);
        xcb_grab_pointer_reply_t *resize_grab = xcb_grab_pointer_reply(conn, resize_grab_cookie, NULL);
        if (!resize_grab || resize_grab->status != XCB_GRAB_STATUS_SUCCESS)
        {
            free(resize_grab);
            return; // ресайз отменяем
        }

        resize.window = window;
        resize.pos_x = event->root_x;
        resize.pos_y = event->root_y;
        
        free(resize_grab);
        return;
    }

    const int16_t x_close = window->current.width - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_min = x_close - BTN_DIAMETER - BTN_OFFSET_X;
    const int16_t x_max = x_min - BTN_DIAMETER - BTN_OFFSET_X;

    // close
    if (event->event_x >= x_close && event->event_x <= x_close + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        if (window->support_wm_delete_window) {close_client(conn, window->client);}
        else {xcb_destroy_window(conn, window->client);}
        return;
    }
    // minimize
    else if (window->support_minimize && event->event_x >= x_min && event->event_x <= x_min + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        window_set_wm_state(conn, window->client, IconicState);
        xcb_unmap_window(conn, window->frame);
        window_set_active(conn, root, 0, active_window);

        window_list_update(conn, root);

        xcb_atom_t states_array[] = {atom_net_wm_state_hidden};
        xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);

        return;
    }
    // maximize
    else if (window->support_maximize && event->event_x >= x_max && event->event_x <= x_max + BTN_DIAMETER && event->event_y < HEADER_HEIGHT)
    {
        if (!window->maximized)
        {
            // окно не максимизировано, максимизируем
            window_maximize(conn, window, screen);

            return;
        }
        else
        {
            // окно максимизировано, восстанавливаем
            window_restore(conn, window);

            return;
        }
    }
    // перетаскивание
    else if (window->support_move)
    {
        xcb_grab_pointer_cookie_t grab_cookie = xcb_grab_pointer(conn, 0, window->frame, XCB_EVENT_MASK_BUTTON_RELEASE | \
                                                                XCB_EVENT_MASK_POINTER_MOTION, XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC, \
                                                                XCB_NONE, XCB_NONE, XCB_CURRENT_TIME);
        xcb_grab_pointer_reply_t *grab = xcb_grab_pointer_reply(conn, grab_cookie, NULL);
        if (!grab || grab->status != XCB_GRAB_STATUS_SUCCESS)
        {
            free(grab);
            return; // перетаскивание отменяем
        }

        move.offset_x = event->root_x - window->current.x;
        move.offset_y = event->root_y - window->current.y;
        move.window = window;

        free(grab);

        return;
    }
}

void window_remove(xcb_connection_t *conn, xcb_window_t window)
{
    if (!ptr) {return;}

    if (ptr->client == window)
    {
        if (ptr->frame != XCB_NONE) xcb_destroy_window(conn, ptr->frame);
        window_t *tmp = ptr->next;
        free(ptr);
        ptr = tmp;
        return;
    }

    window_t *w = ptr;

    for (; w && w->next && w->next->client != window; w=w->next);

    if (w && w->next)
    {
        window_t *tmp = w->next;
        w->next = w->next->next;

        if (tmp->frame != XCB_NONE) xcb_destroy_window(conn, tmp->frame);

        free(tmp);
    }
}

void window_handle_btn_release(xcb_connection_t *conn)
{
    window_apply_pending_motion(conn);

    if (move.window)
    {
        xcb_ungrab_pointer(conn, XCB_CURRENT_TIME);
        move.window = NULL;
    }
    if (resize.window)
    {
        xcb_ungrab_pointer(conn, XCB_CURRENT_TIME);
        resize.window = NULL;
    }
}

void window_handle_motion(xcb_connection_t *conn, xcb_motion_notify_event_t *event)
{
    if (move.window || resize.window)
    {
        pending_motion = true;
        pending_x = event->root_x;
        pending_y = event->root_y;
        return;
    }

    update_cursor(conn, event);
}

void window_unmap(xcb_connection_t *conn, xcb_window_t client)
{
    window_t *window = find_by_window_id(client);
    if (!window) return;
    xcb_unmap_window(conn, window->frame);

    xcb_atom_t states_array[] = {atom_net_wm_state_hidden};
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);
}

void window_handle_enter(xcb_connection_t *conn, xcb_enter_notify_event_t *event, xcb_window_t *active_window, xcb_window_t root)
{
    window_t *window = find_by_frame_id(event->event);
    if (!window) return;

    // окно наверх
    if (RAISE_ON_HOVER && window->stack == STACK_NORMAL)
    {
        const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
        xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_STACK_MODE, stack);
    }

    // фокус
    xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);
    window_set_active(conn, root, window->client, active_window);
}

void window_set_wm_state(xcb_connection_t *conn, xcb_window_t window, wm_state_t state)
{
    uint32_t data[] = {state, 0}; // {state, icon_window=0}
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window, atom_wm_state, atom_wm_state, 32, 2, data);
}

void window_handle_msg(xcb_connection_t *conn, xcb_client_message_event_t *msg, xcb_window_t *active_window, xcb_window_t root, xcb_screen_t *screen)
{
    window_t *window = find_by_window_id(msg->window);
    if (!window) {return;}

    if (msg->type == atom_net_close_window)
    {
        if (window->support_wm_delete_window) {close_client(conn, window->client);}
        else {xcb_destroy_window(conn, window->client);}
    }
    else if (msg->type == atom_net_active_window)
    {
        if (window->frame != XCB_NONE)
        {
            xcb_map_window(conn, window->frame);
            window_set_wm_state(conn, window->client, NormalState);
            xcb_delete_property(conn, window->client, atom_net_wm_state);
            if (window->maximized)
            {
                xcb_atom_t states_array[] = {atom_net_wm_state_maximized_vert, atom_net_wm_state_maximized_horz};
                xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 2, states_array);
            }

            // поднимаем наверх, если надо
            if (window->stack == STACK_NORMAL)
            {
                const uint32_t stack[] = {XCB_STACK_MODE_ABOVE};
                xcb_configure_window(conn, window->frame, XCB_CONFIG_WINDOW_STACK_MODE, stack);
            }

            // фокус даём
            xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, window->client, XCB_CURRENT_TIME);

            window_set_active(conn, root, window->client, active_window);
        }
    }
    else if (msg->type == atom_wm_change_state)
    {
        if (msg->format != 32) {return;}

        window_set_wm_state(conn, window->client, (wm_state_t)msg->data.data32[0]);

        if (window->frame != XCB_NONE)
        {
            if (msg->data.data32[0] == IconicState)
            {
                xcb_unmap_window(conn, window->frame);
                xcb_atom_t states_array[] = {atom_net_wm_state_hidden};
                xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 1, states_array);
            }
            else if (msg->data.data32[0] == NormalState) {xcb_map_window(conn, window->frame);}
        }
    }
    else if (msg->type == atom_net_wm_state)
    {
        if (msg->format != 32) {return;}

        bool is_max = ((msg->data.data32[1] == atom_net_wm_state_maximized_horz) ||
                (msg->data.data32[1] == atom_net_wm_state_maximized_vert) ||
                (msg->data.data32[2] == atom_net_wm_state_maximized_horz) ||
                (msg->data.data32[2] == atom_net_wm_state_maximized_vert));
        bool is_fs = (msg->data.data32[1] == atom_net_wm_state_fullscreen || msg->data.data32[2] == atom_net_wm_state_fullscreen);


        if (msg->data.data32[0] == 1/*1=ADD*/ && is_fs)
        {
            window_maximize(conn, window, screen);
            xcb_atom_t states_array[] = {atom_net_wm_state_maximized_horz, atom_net_wm_state_maximized_vert, atom_net_wm_state_fullscreen};
            xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 3, states_array);
        }
        else if (msg->data.data32[0] == 1/*1=ADD*/ && is_max)
        {
            window_maximize(conn, window, screen);
        }
        else if (msg->data.data32[0] == 0/*0=REMOVE*/ && (is_max || is_fs))
        {
            window_restore(conn, window);
        }
        else if (msg->data.data32[0] == 2/*2=TOGGLE*/ && (is_max || is_fs))
        {
            if (window->maximized)
            {
                window_restore(conn, window);
            }
            else
            {
                window_maximize(conn, window, screen);
                if (is_fs)
                {
                    xcb_atom_t states_array[] = {atom_net_wm_state_maximized_horz, atom_net_wm_state_maximized_vert, atom_net_wm_state_fullscreen};
                    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, window->client, atom_net_wm_state, XCB_ATOM_ATOM, 32, 3, states_array);
                }
            }
        }
    }
}

void window_handle_leave(xcb_connection_t *conn, xcb_leave_notify_event_t *event)
{
    window_t *window = find_by_frame_id(event->event);

    if (!window || window->cursor_type == STD) {return;}

    uint32_t new_cursor = cursor_std;
    xcb_change_window_attributes(conn, window->frame, XCB_CW_CURSOR, &new_cursor);
    window->cursor_type = STD;
}

void window_update_workarea(xcb_connection_t *conn, xcb_window_t root, xcb_screen_t *screen)
{
    uint32_t workarea[4] = {strut_left, strut_top, screen->width_in_pixels  - strut_left - strut_right, screen->height_in_pixels - strut_top  - strut_bottom};
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, root, atom_net_workarea, XCB_ATOM_CARDINAL, 32, 4, workarea);
}
