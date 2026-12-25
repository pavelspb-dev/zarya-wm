#include <xcb/xcb.h>

#include "wm.h"
#include "windowctl.h"
#include "visual.h"


int main()
{
    wm_struct wm;
    wm_init(&wm);
    init_visual(wm.conn, wm.screen);


    while (1)
    {
        xcb_generic_event_t *generic_event = xcb_wait_for_event(wm.conn);
        if (!generic_event)
        {
            wm_log(ERROR, "Соединение с сервером разорвано.");
            wm_exit(wm.conn, 1);
        }

        do
        {
            switch (generic_event->response_type & ~0x80)
            {
                case XCB_MAP_REQUEST:
                {
                    xcb_map_request_event_t *event = (xcb_map_request_event_t *)generic_event;
                    xcb_window_t client = event->window;
                    wm_log(INFO, "Получено MapRequest от окна %u.", client);

                    window_create(wm.conn, client, wm.screen);

                    window_map(wm.conn, client, wm.root, &(wm.active_window));

                    window_list_update(wm.conn, wm.root);

                    break;
                }
                case XCB_CONFIGURE_REQUEST:
                {
                    xcb_configure_request_event_t *event = (xcb_configure_request_event_t *)generic_event;
                    xcb_window_t client = event->window;

                    window_configure(wm.conn, client, wm.root, event->width, event->height, event->x, event->y, event->value_mask);

                    break;
                }
                case XCB_EXPOSE:
                {
                    xcb_expose_event_t *event = (xcb_expose_event_t *)generic_event;

                    if (event->count > 0)
                    {
                        // в очереди ещё есть expose на это окно. Ждём последний
                        break;
                    }

                    window_draw_frame(wm.conn, event->window);

                    break;
                }
                case XCB_BUTTON_PRESS:
                {
                    xcb_button_press_event_t *event = (xcb_button_press_event_t *)generic_event;

                    window_handle_click(wm.conn, event, wm.root, &(wm.active_window), wm.screen);

                    break;
                }
                case XCB_DESTROY_NOTIFY:
                {
                    xcb_destroy_notify_event_t *event = (xcb_destroy_notify_event_t *)generic_event;

                    window_remove(wm.conn, event->window);

                    wm_log(INFO, "Получено DestroyNotify для окна %u. event=%u.", event->window, event->event);

                    window_list_update(wm.conn, wm.root);
                    if (wm.active_window == event->window)
                    {
                        window_set_active(wm.conn, wm.root, 0, &(wm.active_window));
                    }

                    break;
                }
                case XCB_BUTTON_RELEASE:
                {
                    window_handle_btn_release(wm.conn);

                    break;
                }
                case XCB_MOTION_NOTIFY:
                {
                    xcb_motion_notify_event_t *event = (xcb_motion_notify_event_t *)generic_event;

                    window_handle_motion(wm.conn, event);

                    break;
                }
                case XCB_UNMAP_NOTIFY:
                {
                    xcb_unmap_notify_event_t *event = (xcb_unmap_notify_event_t *)generic_event;

                    wm_log(INFO, "Получено UnmapNotify. w=%u, p=%u.", event->window, event->event);

                    // event -- окно-родитель. Если родитель==рут, это либо фрейм, либо чужое окно, либо наше окно при репаренте во фрейм -- игнорируем
                    if (event->event == wm.root) {break;}

                    window_unmap(wm.conn, event->window);

                    window_set_wm_state(wm.conn, event->window, IconicState);

                    break;
                }
                case XCB_ENTER_NOTIFY:
                {
                    xcb_enter_notify_event_t *event = (xcb_enter_notify_event_t *)generic_event;

                    window_handle_enter(wm.conn, event, &(wm.active_window), wm.root);

                    break;
                }
                case XCB_LEAVE_NOTIFY:
                {
                    xcb_leave_notify_event_t *event = (xcb_leave_notify_event_t *)generic_event;

                    window_handle_leave(wm.conn, event);

                    break;
                }
                case XCB_CLIENT_MESSAGE:
                {
                    xcb_client_message_event_t *event = (xcb_client_message_event_t *)generic_event;

                    window_handle_msg(wm.conn, event, &(wm.active_window), wm.root, wm.screen);
                    
                    break;
                }
                case XCB_PROPERTY_NOTIFY:
                {
                    xcb_property_notify_event_t *event = (xcb_property_notify_event_t *)generic_event;
                    if (event->atom == atom_net_wm_strut_partial)
                    {
                        window_read_struts(wm.conn, event->window);
                        window_update_workarea(wm.conn, wm.root, wm.screen);
                    }

                    break;
                }
            }

            free(generic_event);
            generic_event = xcb_poll_for_event(wm.conn);
        } while (generic_event);

        window_apply_pending_motion(wm.conn);
        xcb_flush(wm.conn);
    }

    return 0;
}
