#include "app_webchat.h"

#include <stdint.h>
#include <stdio.h>

#include "aether_font.h"
#include "aether_icons.h"
#include "esp_err.h"
#include "lvgl.h"
#include "mesh_msgs.h"
#include "os_core.h"
#include "os_i18n.h"
#include "os_metrics.h"
#include "svc_net.h"
#include "webchat.h"
#include "webchat_pair_ui.h"
#include "webchat_runtime.h"
#include "webchat_remote.h"

#include "app_webchat_i18n_T.inc"

#define HISTORY_LIMIT 18

static lv_obj_t *s_network;
static lv_obj_t *s_phone;
static lv_obj_t *s_remote;
static lv_obj_t *s_messages;
static lv_obj_t *s_error;
static lv_timer_t *s_timer;
static uint32_t s_revision = UINT32_MAX;

static const char *T(int id)
{
    const char *s = T_STR[os_i18n_lang()][id];
    return s ? s : T_STR[OS_LANG_EN][id];
}

static const char *app_name(void)
{
    return T(T_NAME);
}

static void add_message(const mesh_hist_t *msg)
{
    char text[MESH_TEXT_MAX + 32];
    const char *direction = msg->from == 0 ? T(T_OUTGOING) : T(T_INCOMING);
    snprintf(text, sizeof(text), "%s: %s", direction, msg->text);

    lv_obj_t *label = lv_label_create(s_messages);
    lv_label_set_text(label, text);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_font(label, &aether_font_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(label,
        lv_color_hex(msg->from == 0 ? 0x8bd5ca : 0xe6edf3), LV_PART_MAIN);
}

static void refresh_messages(void)
{
    uint32_t revision = mesh_msgs_revision();
    if (revision == s_revision) {
        return;
    }
    s_revision = revision;

    lv_obj_clean(s_messages);
    int indices[HISTORY_LIMIT];
    int shown = 0;
    int total = mesh_msgs_count();
    for (int i = total - 1; i >= 0; i--) {
        mesh_hist_t *msg = mesh_msgs_at(i);
        if (!msg || msg->reaction || msg->conv.dm || msg->conv.channel != 0 ||
            !mesh_conv_active(&msg->conv)) {
            continue;
        }
        if (shown < HISTORY_LIMIT) indices[shown++] = i;
        else break;
    }

    if (shown == 0) {
        lv_obj_t *empty = lv_label_create(s_messages);
        lv_label_set_text(empty, T(T_NO_MESSAGES));
        lv_obj_set_style_text_font(empty, &aether_font_16, LV_PART_MAIN);
        return;
    }

    for (int i = shown - 1; i >= 0; i--) {
        mesh_hist_t *msg = mesh_msgs_at(indices[i]);
        if (msg) add_message(msg);
    }
    lv_obj_scroll_to_y(s_messages, lv_obj_get_scroll_bottom(s_messages), LV_ANIM_OFF);
}

static void refresh_status(void)
{
    net_status_t net;
    svc_net_get(&net);
    if (net.connected && net.ip[0]) {
        char text[96];
        snprintf(text, sizeof(text), "%s: %s", T(T_NETWORK_CONNECTED), net.ip);
        lv_label_set_text(s_network, text);
    } else {
        lv_label_set_text(s_network, T(T_NETWORK_DISCONNECTED));
    }

    size_t clients = 0;
    if (webchat_client_count(&clients) != ESP_OK) {
        lv_label_set_text(s_phone, T(T_PHONE_STATUS_ERROR));
    } else if (clients == 0) {
        lv_label_set_text(s_phone, T(T_NO_PHONE));
    } else {
        char text[64];
        snprintf(text, sizeof(text), T(T_PHONE_COUNT), (unsigned)clients);
        lv_label_set_text(s_phone, text);
    }

    webchat_remote_status_t remote = webchat_remote_status();
    size_t remote_phones = webchat_remote_phone_count();
    if (remote == WEBCHAT_REMOTE_CONNECTED) {
        char text[80];
        snprintf(text, sizeof(text), T(T_REMOTE_CONNECTED), (unsigned)remote_phones);
        lv_label_set_text(s_remote, text);
    } else if (remote == WEBCHAT_REMOTE_CONNECTING) {
        lv_label_set_text(s_remote, T(T_REMOTE_CONNECTING));
    } else if (remote == WEBCHAT_REMOTE_ERROR) {
        lv_label_set_text(s_remote, T(T_REMOTE_ERROR));
    } else {
        lv_label_set_text(s_remote, T(T_REMOTE_DISABLED));
    }
}

static void refresh_tick(lv_timer_t *timer)
{
    (void)timer;
    refresh_status();
    refresh_messages();
}

static void pairing_clicked(lv_event_t *event)
{
    (void)event;
    webchat_pair_end();
    esp_err_t err = webchat_show_pair_qr(T(T_NAME), T(T_QR_CAPTION));
    if (err != ESP_OK) {
        lv_label_set_text(s_error, T(T_PAIRING_UNAVAILABLE));
        return;
    }

    static void remote_pairing_clicked(lv_event_t *event)
    {
        (void)event;
        esp_err_t err = webchat_show_remote_pair_qr(T(T_NAME), T(T_REMOTE_QR_CAPTION));
        if (err != ESP_OK) {
            lv_label_set_text(s_error, T(T_REMOTE_PAIRING_UNAVAILABLE));
            return;
        }
        lv_label_set_text(s_error, "");
    }
    lv_label_set_text(s_error, "");
}

static lv_obj_t *status_label(lv_obj_t *root)
{
    lv_obj_t *label = lv_label_create(root);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(label, &aether_font_16, LV_PART_MAIN);
    return label;
}

static void on_create(lv_obj_t *root)
{
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(root, 12, LV_PART_MAIN);
    lv_obj_set_style_pad_row(root, 8, LV_PART_MAIN);

    s_network = status_label(root);
    s_phone = status_label(root);
    s_remote = status_label(root);

    lv_obj_t *pair = lv_button_create(root);
    lv_obj_set_width(pair, LV_PCT(100));
    lv_obj_set_height(pair, OS_ROW_MIN);
    lv_obj_add_event_cb(pair, pairing_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *pair_label = lv_label_create(pair);
    lv_label_set_text(pair_label, T(T_SHOW_QR));
    lv_obj_set_style_text_font(pair_label, &aether_font_16, LV_PART_MAIN);
    lv_obj_center(pair_label);

    lv_obj_t *remote_pair = lv_button_create(root);
    lv_obj_set_width(remote_pair, LV_PCT(100));
    lv_obj_set_height(remote_pair, OS_ROW_MIN);
    lv_obj_add_event_cb(remote_pair, remote_pairing_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *remote_pair_label = lv_label_create(remote_pair);
    lv_label_set_text(remote_pair_label, T(T_SHOW_REMOTE_QR));
    lv_obj_set_style_text_font(remote_pair_label, &aether_font_16, LV_PART_MAIN);
    lv_obj_center(remote_pair_label);

    s_error = status_label(root);

    s_messages = lv_obj_create(root);
    lv_obj_set_width(s_messages, LV_PCT(100));
    lv_obj_set_flex_grow(s_messages, 1);
    lv_obj_set_flex_flow(s_messages, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(s_messages, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(s_messages, 8, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(s_messages, LV_SCROLLBAR_MODE_AUTO);

    refresh_status();
    refresh_messages();
    s_timer = lv_timer_create(refresh_tick, 1000, NULL);
}

static void on_destroy(void)
{
    if (s_timer) {
        lv_timer_delete(s_timer);
        s_timer = NULL;
    }
    webchat_pair_end();
    s_network = NULL;
    s_phone = NULL;
    s_remote = NULL;
    s_messages = NULL;
    s_error = NULL;
    s_revision = UINT32_MAX;
}

static const os_app_t APP = {
    .id = "webchat",
    .name = app_name,
    .icon = AETHER_SYM_QR,
    .color = 0x287f87,
    .on_create = on_create,
    .on_destroy = on_destroy,
};

void app_webchat_register(void)
{
    os_app_register(&APP);
}
