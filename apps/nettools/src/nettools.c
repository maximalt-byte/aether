#include "aether/app.h"
#include "os_http.h"
#include <stdio.h>

static lv_obj_t *status_label;
static lv_obj_t *check_button;
static lv_timer_t *poll_timer;
static bool busy;

static void refresh_state(lv_timer_t *timer)
{
    (void)timer;
    if (!busy || !status_label) return;
    os_http_t result = {.size = sizeof(result)};
    if (os_http_result(&result)) {
        char text[100];
        snprintf(text, sizeof(text), "HTTPS OK: %d (%u bytes)", result.status, (unsigned)result.len);
        lv_label_set_text(status_label, text);
        os_http_stop();
        busy = false;
    } else if (result.state != OS_HTTP_BUSY) {
        char text[100];
        snprintf(text, sizeof(text), "HTTPS failed (state %d, HTTP %d)", (int)result.state, result.status);
        lv_label_set_text(status_label, text);
        os_http_stop();
        busy = false;
    }
    if (!busy && check_button) lv_obj_remove_state(check_button, LV_STATE_DISABLED);
}

static void check_clicked(lv_event_t *event)
{
    (void)event;
    if (busy) return;
    if (!os_http_get("https://<scrubbed-url-domain>", 4096)) {
        lv_label_set_text(status_label, "Could not start HTTPS test");
        return;
    }
    busy = true;
    lv_label_set_text(status_label, "Checking HTTPS connectivity...");
    lv_obj_add_state(check_button, LV_STATE_DISABLED);
}

static void on_create(lv_obj_t *root)
{
    busy = false;
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(root, 16, 0);
    lv_obj_set_style_pad_row(root, 12, 0);
    lv_obj_t *title = lv_label_create(root);
    lv_label_set_text(title, "Network Tools v0.1");
    status_label = lv_label_create(root);
    lv_label_set_text(status_label, "Test the active network via HTTPS.\nNot a Wi-Fi scan or speed test.");
    lv_label_set_long_mode(status_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(status_label, lv_pct(95));
    check_button = lv_button_create(root);
    lv_obj_t *caption = lv_label_create(check_button);
    lv_label_set_text(caption, "Check connection");
    lv_obj_center(caption);
    lv_obj_add_event_cb(check_button, check_clicked, LV_EVENT_CLICKED, NULL);
    poll_timer = lv_timer_create(refresh_state, 300, NULL);
}

static void on_destroy(void)
{
    if (poll_timer) { lv_timer_delete(poll_timer); poll_timer = NULL; }
    if (busy) os_http_stop();
    busy = false;
    status_label = NULL;
    check_button = NULL;
}

static const aether_app_t APP = {
    .api = AETHER_API,
    .on_create = on_create,
    .on_destroy = on_destroy,
};
AETHER_APP(APP)
