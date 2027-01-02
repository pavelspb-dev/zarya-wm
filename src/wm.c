#include "wm.h"

wm_t wm;


static inline void init_atom(const char *str, xcb_atom_t *atom)
{
    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(wm.conn, 0, strlen(str), str);
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(wm.conn, cookie, NULL);
    if (reply)
    {
        *atom = reply->atom;
        free(reply);
    }
    else
    {
        wm_log(ERROR, "Не удалось создать атом \"%s\".", str);
        wm_exit(1);
    }
}

void wm_init(wm_t *wm)
{
    wm->conn = xcb_connect(NULL, NULL); // имя дисплея нужно взять из переменной окружения, поэтому передаю NULL. screen_number не надо, тоже NULL
    if (xcb_connection_has_error(wm->conn))
    {
        wm_log(ERROR, "Не удалось подключиться к X-серверу.");
        wm_exit(1);
    }
    wm->screen = xcb_setup_roots_iterator(xcb_get_setup(wm->conn)).data;
    wm->root = wm->screen->root;

    wm_log(INFO, "Подключение к X-серверу успешно.");

    const uint32_t mask = XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY;
    xcb_void_cookie_t cookie = xcb_change_window_attributes_checked(wm->conn, wm->root, XCB_CW_EVENT_MASK, &mask);
    xcb_generic_error_t *error = xcb_request_check(wm->conn, cookie);
    if (error)
    {
        wm_log(ERROR, "Возможно, в системе уже работает другой оконный менеджер.");
        free(error);
        wm_exit(1);
    }
    free(error);

    init_atom("_NET_SUPPORTING_WM_CHECK", &wm->atoms.net_supporting_wm_check);
    init_atom("UTF8_STRING", &wm->atoms.utf8_string);
    init_atom("_NET_WM_NAME", &wm->atoms.net_wm_name);
    init_atom("WM_STATE", &wm->atoms.wm_state);
    init_atom("_NET_SUPPORTED", &wm->atoms.net_supported);
    init_atom("_NET_CLIENT_LIST", &wm->atoms.net_client_list);
    init_atom("_NET_CLIENT_LIST_STACKING", &wm->atoms.net_client_list_stacking);
    init_atom("_NET_ACTIVE_WINDOW", &wm->atoms.net_active_window);
    init_atom("WM_DELETE_WINDOW", &wm->atoms.wm_delete_window);
    init_atom("WM_PROTOCOLS", &wm->atoms.wm_protocols);
    init_atom("_NET_CLOSE_WINDOW", &wm->atoms.net_close_window);
    init_atom("WM_CHANGE_STATE", &wm->atoms.wm_change_state);
    init_atom("_NET_WM_WINDOW_TYPE", &wm->atoms.net_wm_window_type);
    init_atom("_NET_WM_WINDOW_TYPE_DESKTOP", &wm->atoms.net_wm_window_type_desktop);
    init_atom("_NET_WM_WINDOW_TYPE_DOCK", &wm->atoms.net_wm_window_type_dock);
    init_atom("_NET_WM_WINDOW_TYPE_TOOLBAR", &wm->atoms.net_wm_window_type_toolbar);
    init_atom("_NET_WM_WINDOW_TYPE_MENU", &wm->atoms.net_wm_window_type_menu);
    init_atom("_NET_WM_WINDOW_TYPE_UTILITY", &wm->atoms.net_wm_window_type_utility);
    init_atom("_NET_WM_WINDOW_TYPE_SPLASH", &wm->atoms.net_wm_window_type_splash);
    init_atom("_NET_WM_WINDOW_TYPE_DIALOG", &wm->atoms.net_wm_window_type_dialog);
    init_atom("_NET_WM_WINDOW_TYPE_NORMAL", &wm->atoms.net_wm_window_type_normal);
    init_atom("_NET_WM_STATE", &wm->atoms.net_wm_state);
    init_atom("_NET_WM_STATE_HIDDEN", &wm->atoms.net_wm_state_hidden);
    init_atom("_NET_WM_STATE_MAXIMIZED_VERT", &wm->atoms.net_wm_state_maximized_vert);
    init_atom("_NET_WM_STATE_MAXIMIZED_HORZ", &wm->atoms.net_wm_state_maximized_horz);
    init_atom("_NET_WM_STATE_FULLSCREEN", &wm->atoms.net_wm_state_fullscreen);
    init_atom("_NET_WM_STRUT_PARTIAL", &wm->atoms.net_wm_strut_partial);
    init_atom("_NET_WORKAREA", &wm->atoms.net_workarea);
    init_atom("_MOTIF_WM_HINTS", &wm->atoms.motif_wm_hints);

    // создание wmcw
    xcb_window_t wmcw = xcb_generate_id(wm->conn);

    const uint32_t values[] = {wm->screen->black_pixel, 0};
    xcb_void_cookie_t c = xcb_create_window_checked(wm->conn, XCB_COPY_FROM_PARENT, wmcw, wm->root, 0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT, \
                                                    wm->screen->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, values);
    xcb_generic_error_t *err = xcb_request_check(wm->conn, c);
    if (err)
    {
        wm_log(ERROR, "Ошибка создания WMCW: %u", err->error_code);
        wm_exit(1);
    }

    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wmcw, wm->atoms.net_supporting_wm_check, XCB_ATOM_WINDOW, 32, 1, &wmcw);
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wmcw, wm->atoms.net_wm_name, wm->atoms.utf8_string, 8, (uint32_t)strlen(WM_NAME), WM_NAME);


    set_active_window((xcb_window_t)0);
    update_windows_list();

    // настройка root-окна
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wm->root, wm->atoms.net_supporting_wm_check, XCB_ATOM_WINDOW, 32, 1, &wmcw);

    xcb_atom_t data[EWMH_FEATURES_NUM] = EWMH_FEATURES;
    xcb_change_property(wm->conn, XCB_PROP_MODE_REPLACE, wm->root, wm->atoms.net_supported, XCB_ATOM_ATOM, 32, EWMH_FEATURES_NUM, data);

    update_workarea();


    xcb_flush(wm->conn);
}

[[noreturn]] void wm_exit(const int return_code)
{
    xcb_disconnect(wm.conn);
    wm_log(INFO, "Выход с кодом возврата %d", return_code);
    exit(return_code);
}

void wm_log(log_type_t type, const char *msg, ...)
{
    if (LOG_LEVEL <= type)
    {
        va_list args;
        va_start(args, msg);

        switch (type)
        {
            case INFO:
                fprintf(stderr, "[info] ");
                break;
            case ERROR:
                fprintf(stderr, "[error] ");
                break;
        }

        fprintf(stderr, "[ZaryaWM] ");
        vfprintf(stderr, msg, args);
        fprintf(stderr, "\n");

        va_end(args);
    }
}
