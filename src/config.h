#ifndef ZARYAWM_CONFIG
#define ZARYAWM_CONFIG

// ВНИМАНИЕ! Изменяйте только если знаете, что делаете!
#define EWMH_FEATURES { \
    atom_net_supported, \
    atom_net_supporting_wm_check, \
    atom_net_wm_name, \
    atom_net_client_list, \
    atom_net_client_list_stacking, \
    atom_net_active_window, \
    atom_net_close_window, \
    atom_net_wm_window_type, \
    atom_net_wm_window_type_desktop, \
    atom_net_wm_window_type_dock, \
    atom_net_wm_window_type_toolbar, \
    atom_net_wm_window_type_menu, \
    atom_net_wm_window_type_utility, \
    atom_net_wm_window_type_splash, \
    atom_net_wm_window_type_dialog, \
    atom_net_wm_window_type_normal, \
    atom_net_wm_state, \
    atom_net_wm_state_maximized_vert, \
    atom_net_wm_state_maximized_horz, \
    atom_net_wm_state_fullscreen \
}
#define EWMH_FEATURES_NUM 20

// Здесь можно свободно экспериментировать
// LOG_LEVEL: 1=всё, 2=только ошибки, 3=ничего. Рекоммендуется 2.
#define LOG_LEVEL 1
// BORDER_WIDTH: Ширина рамки в пикселях.
#define BORDER_WIDTH 8
// HEADER_HEIGHT: Высота заголовка окна в пикселях.
#define HEADER_HEIGHT 30
// BTN_OFFSET_X: Отступ(в пикселях) между кнопками.
#define BTN_OFFSET_X 6
// BTN_OFFSET_Y: Отступ(в пикселях) сверху и снизу от кнопок.
#define BTN_OFFSET_Y 6
// BTN_DIAMETER: Изменять не рекоммендуется. Для изменения размера кнопок используйте BTN_OFFSET_Y и HEADER_HEIGHT.
#define BTN_DIAMETER (HEADER_HEIGHT - 2 * BTN_OFFSET_Y)
// MIN_WINDOW_{X, Y}: Уменьшать не рекомендуется, это может привести к ошибкам.
#define MIN_WINDOW_Y 300
#define MIN_WINDOW_X 400
// RAISE_ON_HOVER: Если true, то окна всплывают наверх при наведении курсора. Если не хотите этого -- поставьте false.
#define RAISE_ON_HOVER true
// Менять можно, но кавычки обязательны
#define WM_NAME "ZaryaWM"

#endif
