#include "wm.h"


xcb_atom_t atom_net_supporting_wm_check = XCB_ATOM_NONE;
xcb_atom_t atom_utf8_string = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_name = XCB_ATOM_NONE;
xcb_atom_t atom_wm_state = XCB_ATOM_NONE;
xcb_atom_t atom_net_supported = XCB_ATOM_NONE;
xcb_atom_t atom_net_client_list = XCB_ATOM_NONE;
xcb_atom_t atom_net_client_list_stacking = XCB_ATOM_NONE;
xcb_atom_t atom_net_active_window = XCB_ATOM_NONE;
xcb_atom_t atom_wm_delete_window = XCB_ATOM_NONE;
xcb_atom_t atom_wm_protocols = XCB_ATOM_NONE;
xcb_atom_t atom_net_close_window = XCB_ATOM_NONE;
xcb_atom_t atom_wm_change_state = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_desktop = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_dock = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_toolbar = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_menu = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_utility = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_splash = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_dialog = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_window_type_normal = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_state = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_state_hidden = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_state_maximized_vert = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_state_maximized_horz = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_state_fullscreen = XCB_ATOM_NONE;
xcb_atom_t atom_net_wm_strut_partial = XCB_ATOM_NONE;
xcb_atom_t atom_net_workarea = XCB_ATOM_NONE;


static inline void init_atom(xcb_connection_t *conn, const char *str, xcb_atom_t *atom)
{

    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(conn, 0, strlen(str), str);
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(conn, cookie, NULL);
    if (reply)
    {
        *atom = reply->atom;
        free(reply);
    }
    else
    {
        wm_log(ERROR, "Не удалось создать атом \"%s\".", str);
        wm_exit(conn, 1);
    }
}

static inline void wm_check_atom(xcb_connection_t *conn, xcb_atom_t atom, const char *atom_name)
{
    if (atom == XCB_ATOM_NONE)
    {
        wm_log(ERROR, "Атом \"%s\" не зарегистрирован.", atom_name);
        wm_exit(conn, 1);
    }
}

void wm_exit(xcb_connection_t *conn, int return_code)
{
    xcb_disconnect(conn);
    wm_log(INFO, "Выход с кодом возврата %d", return_code);
    exit(return_code);
}

void wm_log(log_type type, const char *msg, ...)
{
    if (LOG_LEVEL <= type)
    {
        va_list args;
        va_start(args, msg);

        switch (type)
        {
            case INFO:
                fprintf(stderr, "[INFO] ");
                break;
            case ERROR:
                fprintf(stderr, "[ERROR] ");
                break;

        }
        fprintf(stderr, "[ZaryaWM] ");
        vfprintf(stderr, msg, args);
        fprintf(stderr, "\n");

        va_end(args);
    }
}

void wm_init(wm_struct *wm)
{
    int screen_number;
    wm->conn = xcb_connect(NULL, &screen_number); // имя дисплея нужно взять из переменной окружения, поэтому передаю NULL
    if (xcb_connection_has_error(wm->conn))
    {
        wm_log(ERROR, "Не удалось подключиться к X-серверу.");
        wm_exit(wm->conn, 1);
    }
    wm->screen = xcb_setup_roots_iterator(xcb_get_setup(wm->conn)).data;
    wm->root = wm->screen->root;

    wm_log(INFO, "Подключение к X server успешно.\n - Номер экрана: %d.\n - Root-window: %u", screen_number, wm->root);

    const uint32_t mask = XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY;
    xcb_void_cookie_t cookie = xcb_change_window_attributes_checked(wm->conn, wm->root, XCB_CW_EVENT_MASK, &mask);
    xcb_generic_error_t *error = xcb_request_check(wm->conn, cookie);
    if (error)
    {
        wm_log(ERROR, "Возможно, в системе уже работает другой оконный менеджер.");
        free(error);
        wm_exit(wm->conn, 1);
    }
    free(error);

    init_atom(wm->conn, "_NET_SUPPORTING_WM_CHECK", &atom_net_supporting_wm_check);
    init_atom(wm->conn, "UTF8_STRING", &atom_utf8_string);
    init_atom(wm->conn, "_NET_WM_NAME", &atom_net_wm_name);
    init_atom(wm->conn, "WM_STATE", &atom_wm_state);
    init_atom(wm->conn, "_NET_SUPPORTED", &atom_net_supported);
    init_atom(wm->conn, "_NET_CLIENT_LIST", &atom_net_client_list);
    init_atom(wm->conn, "_NET_CLIENT_LIST_STACKING", &atom_net_client_list_stacking);
    init_atom(wm->conn, "_NET_ACTIVE_WINDOW", &atom_net_active_window);
    init_atom(wm->conn, "WM_DELETE_WINDOW", &atom_wm_delete_window);
    init_atom(wm->conn, "WM_PROTOCOLS", &atom_wm_protocols);
    init_atom(wm->conn, "_NET_CLOSE_WINDOW", &atom_net_close_window);
    init_atom(wm->conn, "WM_CHANGE_STATE", &atom_wm_change_state);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE", &atom_net_wm_window_type);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_DESKTOP", &atom_net_wm_window_type_desktop);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_DOCK", &atom_net_wm_window_type_dock);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_TOOLBAR", &atom_net_wm_window_type_toolbar);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_MENU", &atom_net_wm_window_type_menu);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_UTILITY", &atom_net_wm_window_type_utility);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_SPLASH", &atom_net_wm_window_type_splash);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_DIALOG", &atom_net_wm_window_type_dialog);
    init_atom(wm->conn, "_NET_WM_WINDOW_TYPE_NORMAL", &atom_net_wm_window_type_normal);
    init_atom(wm->conn, "_NET_WM_STATE", &atom_net_wm_state);
    init_atom(wm->conn, "_NET_WM_STATE_HIDDEN", &atom_net_wm_state_hidden);
    init_atom(wm->conn, "_NET_WM_STATE_MAXIMIZED_VERT", &atom_net_wm_state_maximized_vert);
    init_atom(wm->conn, "_NET_WM_STATE_MAXIMIZED_HORZ", &atom_net_wm_state_maximized_horz);
    init_atom(wm->conn, "_NET_WM_STATE_FULLSCREEN", &atom_net_wm_state_fullscreen);
    init_atom(wm->conn, "_NET_WM_STRUT_PARTIAL", &atom_net_wm_strut_partial);
    init_atom(wm->conn, "_NET_WORKAREA", &atom_net_workarea);

    // создание wmcw
    wm_check_atom(wm->conn, atom_net_supporting_wm_check, "_NET_SUPPORTING_WM_CHECK");
    wm_check_atom(wm->conn, atom_net_wm_name, "_NET_WM_NAME");
    wm_check_atom(wm->conn, atom_utf8_string, "UTF8_STRING");

    xcb_window_t wmcw = xcb_generate_id(wm->conn);

    const uint32_t values[] = {wm->screen->black_pixel, 0};
    xcb_void_cookie_t c = xcb_create_window_checked(wm->conn, XCB_COPY_FROM_PARENT, wmcw, wm->root, 0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT, \
                                                    wm->screen->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, values);
    xcb_generic_error_t *err = xcb_request_check(wm->conn, c);
    if (err)
    {
        wm_log(ERROR, "Ошибка создания WMCW: %u", err->error_code);
        wm_exit(wm->conn, 1);
    }

    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wmcw, atom_net_supporting_wm_check, XCB_ATOM_WINDOW, 32, 1, &wmcw);
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wmcw, atom_net_wm_name, atom_utf8_string, 8, (uint32_t)strlen(WM_NAME), WM_NAME);


    window_set_active(wm->conn, wm->root, 0, &(wm->active_window));
    window_list_update(wm->conn, wm->root);

    // настройка root-окна
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wm->root, atom_net_supporting_wm_check, XCB_ATOM_WINDOW, 32, 1, &wmcw);

    xcb_atom_t data[EWMH_FEATURES_NUM] = EWMH_FEATURES;
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wm->root, atom_net_supported, XCB_ATOM_ATOM, 32, EWMH_FEATURES_NUM, data);

    window_update_workarea(wm->conn, wm->root, wm->screen);


    xcb_flush(wm->conn);
}
