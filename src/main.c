#include <stdbool.h>
#include <xcb/xkb.h>

#include "def.h"
#include "wm.h"
#include "eventctl.h"
#include "visual.h"
#include "keyboard.h"


int main()
{
    wm_init(&wm);
    visual_init();
    keyboard_init();


    while (true)
    {
        xcb_generic_event_t *generic_event = xcb_wait_for_event(wm.conn);
        if (!generic_event)
        {
            wm_log(ERROR, "Соединение с сервером разорвано.");
            wm_exit(1);
        }

        do
        {
            switch (generic_event->response_type & -129)
            {
                case XCB_MAP_REQUEST:
                {
                    handle_map_request((xcb_map_request_event_t *)generic_event);
                    
                    break;
                }
                case XCB_CONFIGURE_REQUEST:
                {
                    handle_configure_request((xcb_configure_request_event_t *)generic_event);
                    break;
                }
                case XCB_EXPOSE:
                {
                    handle_expose((xcb_expose_event_t *)generic_event);
                    break;
                }
                case XCB_DESTROY_NOTIFY:
                {
                    handle_destroy_notify((xcb_destroy_notify_event_t *)generic_event);
                    break;
                }
                case XCB_UNMAP_NOTIFY:
                {
                    handle_unmap_notify((xcb_unmap_notify_event_t *)generic_event);
                    break;
                }
                case XCB_ENTER_NOTIFY:
                {
                    handle_enter_notify((xcb_enter_notify_event_t *)generic_event);
                    break;
                }
                case XCB_MOTION_NOTIFY:
                {
                    handle_motion_notify((xcb_motion_notify_event_t *)generic_event);
                    break;
                }
                case XCB_LEAVE_NOTIFY:
                {
                    handle_leave_notify((xcb_leave_notify_event_t *)generic_event);
                    break;
                }
                case XCB_BUTTON_PRESS:
                {
                    handle_button_press((xcb_button_press_event_t *)generic_event);
                    break;
                }
                case XCB_BUTTON_RELEASE:
                {
                    handle_button_release();
                    break;
                }
                case XCB_CLIENT_MESSAGE:
                {
                    handle_client_message((xcb_client_message_event_t *)generic_event);
                    break;
                }
                case XCB_PROPERTY_NOTIFY:
                {
                    handle_property_notify((xcb_property_notify_event_t *)generic_event);
                    break;
                }
                case XCB_KEY_PRESS:
                {
                    handle_key_press();
                    break;
                }
            }

            free(generic_event);
            generic_event = xcb_poll_for_event(wm.conn);
        } while (generic_event);

        window_apply_pending_motion();
        xcb_flush(wm.conn);
    }
}
