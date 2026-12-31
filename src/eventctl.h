#ifndef ZARYAWM_EVENTCTL
#define ZARYAWM_EVENTCTL

#include "def.h"
#include "windowctl.h"
#include "wm.h"
#include "visual.h"
#include "ewmh.h"


void handle_map_request(xcb_map_request_event_t *event);
void handle_configure_request(xcb_configure_request_event_t *event);
void handle_destroy_notify(xcb_destroy_notify_event_t *event);
void handle_unmap_notify(xcb_unmap_notify_event_t *event);
void handle_enter_notify(xcb_enter_notify_event_t *event);
void handle_motion_notify(xcb_motion_notify_event_t *event);
void handle_leave_notify(xcb_leave_notify_event_t *event);
void handle_expose(xcb_expose_event_t *event);
void handle_button_press(xcb_button_press_event_t *event);
void handle_button_release();
void handle_client_message(xcb_client_message_event_t *event);
void handle_property_notify(xcb_property_notify_event_t *event);

#endif
