/* Aether Chat external app shell. Uses only the LVGL UI surface seen in 2048. */
#include <stdbool.h>
#include <stdio.h>
#include "aether/app.h"
#include "lvgl.h"

static lv_obj_t *s_root;
static lv_obj_t *s_status;
static lv_obj_t *s_history;
static lv_obj_t *s_input;
static lv_obj_t *s_info;

static lv_obj_t *label(lv_obj_t *parent, const char *value, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN);
    lv_label_set_text(obj, value);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(obj, lv_pct(100));
    return obj;
}

static void info_cb(lv_event_t *event)
{
    (void)event;
    if (s_info) {
        lv_label_set_text(s_info,
            "The .aeapp UI is running. Local HTTP/WebSocket chat must be started "
            "by Aether firmware; this app cannot start that server through SDK 1.4.");
    }
}

static void send_cb(lv_event_t *event)
{
    (void)event;
    if (!s_input || !s_history) return;
    const char *message = lv_textarea_get_text(s_input);
    if (!message || !message[0]) return;
    /* Local UI only: do not pretend this is sent to the phone or mesh. */
    lv_label_set_text(s_history, "Message not sent: firmware bridge unavailable to external app.");
    lv_textarea_set_text(s_input, "");
}

static void on_create(lv_obj_t *root)
{
    s_root = root;
    lv_obj_set_scrollable(root, true);
    lv_obj_set_style_bg_color(root, lv_color_hex(0x101827), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(root, 20, LV_PART_MAIN);
    lv_obj_set_style_pad_row(root, 16, LV_PART_MAIN);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    label(root, "AETHER CHAT", 0xe9d5ff);
    s_status = label(root, "Local bridge: not connected", 0xfbbf24);
    s_history = label(root, "Welcome to Aether Chat", 0xe2e8f0);
    s_input = lv_textarea_create(root);
    lv_obj_set_width(s_input, lv_pct(100));
    lv_textarea_set_placeholder_text(s_input, "Write a message...");
    lv_textarea_set_max_length(s_input, 240);
    lv_obj_t *send = lv_button_create(root);
    lv_obj_set_width(send, lv_pct(100));
    lv_obj_add_event_cb(send, send_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *caption = lv_label_create(send);
    lv_label_set_text(caption, "Send (test only)");
    lv_obj_center(caption);
    lv_obj_t *details = lv_button_create(root);
    lv_obj_set_width(details, lv_pct(100));
    lv_obj_add_event_cb(details, info_cb, LV_EVENT_CLICKED, NULL);
    caption = lv_label_create(details);
    lv_label_set_text(caption, "Connection information");
    lv_obj_center(caption);
    s_info = label(root, "QR pairing and phone messaging require the firmware bridge API.", 0x94a3b8);
}

static void on_destroy(void)
{
    s_root = NULL;
    s_status = NULL;
    s_history = NULL;
    s_input = NULL;
    s_info = NULL;
}

static const aether_app_t APP = {
    .api = AETHER_API,
    .on_create = on_create,
    .on_destroy = on_destroy,
};
AETHER_APP(APP)
