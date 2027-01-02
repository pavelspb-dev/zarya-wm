#ifndef ZARYAWM_DEF
#define ZARYAWM_DEF

#include <xcb/xcb.h>
#include <stddef.h>
#include <stdbool.h>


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
    bool hidden;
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
    struct window_struct *parent;
} window_t;

typedef enum
{
    WithdrawnState = 0, // не отображается
    NormalState = 1, // показано
    IconicState = 3 // свёрнуто в иконку
} wm_state_t;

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
    xcb_atom_t net_supporting_wm_check;
    xcb_atom_t utf8_string;
    xcb_atom_t net_wm_name;
    xcb_atom_t wm_state;
    xcb_atom_t net_supported;
    xcb_atom_t net_client_list;
    xcb_atom_t net_client_list_stacking;
    xcb_atom_t net_active_window;
    xcb_atom_t wm_delete_window;
    xcb_atom_t wm_protocols;
    xcb_atom_t net_close_window;
    xcb_atom_t wm_change_state;
    xcb_atom_t net_wm_window_type;
    xcb_atom_t net_wm_window_type_desktop;
    xcb_atom_t net_wm_window_type_dock;
    xcb_atom_t net_wm_window_type_toolbar;
    xcb_atom_t net_wm_window_type_menu;
    xcb_atom_t net_wm_window_type_utility;
    xcb_atom_t net_wm_window_type_splash;
    xcb_atom_t net_wm_window_type_dialog;
    xcb_atom_t net_wm_window_type_normal;
    xcb_atom_t net_wm_state;
    xcb_atom_t net_wm_state_hidden;
    xcb_atom_t net_wm_state_maximized_vert;
    xcb_atom_t net_wm_state_maximized_horz;
    xcb_atom_t net_wm_state_fullscreen;
    xcb_atom_t net_wm_strut_partial;
    xcb_atom_t net_workarea;
    xcb_atom_t motif_wm_hints;
} atoms_t;

typedef enum
{
    INFO = 1,
    ERROR = 2
} log_type_t;

typedef struct
{
    xcb_alloc_color_reply_t *color_bg;
    xcb_alloc_color_reply_t *color_btn_close;
    xcb_alloc_color_reply_t *color_btn_min;
    xcb_alloc_color_reply_t *color_btn_max;
    xcb_gcontext_t gc_btn_close;
    xcb_gcontext_t gc_btn_min;
    xcb_gcontext_t gc_btn_max;
    xcb_gcontext_t gc_bg;
    xcb_font_t font_cursor;
    xcb_cursor_t cursor_hand;
    xcb_cursor_t cursor_std;
    xcb_cursor_t cursor_rr;
    xcb_cursor_t cursor_rl;
    xcb_cursor_t cursor_rd;
    xcb_cursor_t cursor_rdr;
    xcb_cursor_t cursor_rdl;
} visual_t;

typedef struct
{
    xcb_connection_t *conn;
    xcb_screen_t *screen;
    xcb_window_t root;
    xcb_window_t active_window;
    window_t *window_ptr;
    atoms_t atoms;
    visual_t visual;

    struct
    {
        window_t *window;
        int pos_x;
        int pos_y;
        ResizeEnum type;
    } resize;

    struct
    {
        window_t *window;
        int16_t offset_x;
        int16_t offset_y;
    } move;

    bool xkb;
    uint32_t strut_left;
    uint32_t strut_right;
    uint32_t strut_top;
    uint32_t strut_bottom;
    bool pending_motion;
    int16_t pending_x;
    int16_t pending_y;
} wm_t;


extern wm_t wm;


#define EWMH_FEATURES { \
    wm->atoms.net_supported, \
    wm->atoms.net_supporting_wm_check, \
    wm->atoms.net_wm_name, \
    wm->atoms.net_client_list, \
    wm->atoms.net_client_list_stacking, \
    wm->atoms.net_active_window, \
    wm->atoms.net_close_window, \
    wm->atoms.net_wm_window_type, \
    wm->atoms.net_wm_window_type_desktop, \
    wm->atoms.net_wm_window_type_dock, \
    wm->atoms.net_wm_window_type_toolbar, \
    wm->atoms.net_wm_window_type_menu, \
    wm->atoms.net_wm_window_type_utility, \
    wm->atoms.net_wm_window_type_splash, \
    wm->atoms.net_wm_window_type_dialog, \
    wm->atoms.net_wm_window_type_normal, \
    wm->atoms.net_wm_state, \
    wm->atoms.net_wm_state_maximized_vert, \
    wm->atoms.net_wm_state_maximized_horz, \
    wm->atoms.net_wm_state_fullscreen \
}
#define EWMH_FEATURES_NUM 20

// 1=всё, 2=ошибки
#define LOG_LEVEL 1
#define BORDER_WIDTH 8
#define HEADER_HEIGHT 30
#define BTN_OFFSET_X 6
#define BTN_OFFSET_Y 6
#define BTN_DIAMETER (HEADER_HEIGHT - 2 * BTN_OFFSET_Y)
#define MIN_WINDOW_Y 300
#define MIN_WINDOW_X 400
// чтобы отключить raise-on-hover, замените на 0
#define RAISE_ON_HOVER 1
#define WM_NAME "ZaryaWM"


#define LAYOUT_SWITCH_ALT_SHIFT
// #define LAYOUT_SWITCH_SUPER_SPACE


#define SUPPORT_DESKTOP_DECOR false
#define SUPPORT_DESKTOP_MAXIMIZE false
#define SUPPORT_DESKTOP_MINIMIZE false
#define SUPPORT_DESKTOP_ACTIVE false
#define SUPPORT_DESKTOP_RESIZE false
#define SUPPORT_DESKTOP_MOVE false
#define DESKTOP_STACK_MODE STACK_DOWN

#define SUPPORT_DIALOG_DECOR true
#define SUPPORT_DIALOG_MAXIMIZE false
#define SUPPORT_DIALOG_MINIMIZE false
#define SUPPORT_DIALOG_ACTIVE true
#define SUPPORT_DIALOG_RESIZE false
#define SUPPORT_DIALOG_MOVE true
#define DIALOG_STACK_MODE STACK_NORMAL

#define SUPPORT_DOCK_DECOR false
#define SUPPORT_DOCK_MAXIMIZE false
#define SUPPORT_DOCK_MINIMIZE false
#define SUPPORT_DOCK_ACTIVE false
#define SUPPORT_DOCK_RESIZE false
#define SUPPORT_DOCK_MOVE false
#define DOCK_STACK_MODE STACK_UP

#define SUPPORT_MENU_DECOR true
#define SUPPORT_MENU_MAXIMIZE false
#define SUPPORT_MENU_MINIMIZE false
#define SUPPORT_MENU_ACTIVE true
#define SUPPORT_MENU_RESIZE false
#define SUPPORT_MENU_MOVE true
#define MENU_STACK_MODE STACK_NORMAL

#define SUPPORT_NORMAL_DECOR true
#define SUPPORT_NORMAL_MAXIMIZE true
#define SUPPORT_NORMAL_MINIMIZE true
#define SUPPORT_NORMAL_ACTIVE true
#define SUPPORT_NORMAL_RESIZE true
#define SUPPORT_NORMAL_MOVE true
#define NORMAL_STACK_MODE STACK_NORMAL

#define SUPPORT_SPLASH_DECOR false
#define SUPPORT_SPLASH_MAXIMIZE false
#define SUPPORT_SPLASH_MINIMIZE false
#define SUPPORT_SPLASH_ACTIVE true
#define SUPPORT_SPLASH_RESIZE false
#define SUPPORT_SPLASH_MOVE true
#define SPLASH_STACK_MODE STACK_NORMAL

#define SUPPORT_TOOLBAR_DECOR true
#define SUPPORT_TOOLBAR_MAXIMIZE false
#define SUPPORT_TOOLBAR_MINIMIZE false
#define SUPPORT_TOOLBAR_ACTIVE true
#define SUPPORT_TOOLBAR_RESIZE false
#define SUPPORT_TOOLBAR_MOVE true
#define TOOLBAR_STACK_MODE STACK_NORMAL

#define SUPPORT_UTILITY_DECOR true
#define SUPPORT_UTILITY_MAXIMIZE false
#define SUPPORT_UTILITY_MINIMIZE false
#define SUPPORT_UTILITY_ACTIVE true
#define SUPPORT_UTILITY_RESIZE false
#define SUPPORT_UTILITY_MOVE true
#define UTILITY_STACK_MODE STACK_NORMAL


#endif
