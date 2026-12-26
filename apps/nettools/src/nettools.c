#include "aether/app.h"
#include "os_http.h"
#include <stdio.h>

static lv_obj_t *message;
static lv_obj_t *button;
static lv_timer_t *timer;
static bool pending;

static void poll(lv_timer_t *t)
{
    (void)t;
    if (!pending) return;
    os_http_t r = {.size = sizeof(r)};
    if (os_http_result(&r)) {
        char buf[96];
        snprintf(buf, sizeof(buf), "HTTPS OK: %d (%u bytes)", r.status, (unsigned)r.len);
        lv_label_set_text(message, buf);
    } else if (r.state == OS_HTTP_BUSY) {
        return;
    } else {
        char buf[96];
        snprintf(buf, sizeof(buf), "HTTPS failed: state %d, HTTP %d", (int)r.state, r.status);
        lv_label_set_text(message, buf);
    }
    os_http_stop();
    pending = false;
    lv_obj_remove_state(button, LV_STATE_DISABLED);
}

static void start(lv_event_t *e)
{
    (void)e;
    if (pending) return;
    if (!os_http_get("https://<scrubbed-url-domain>", 4096)) {
        lv_label_set_text(message, "HTTPS request could not start");
        return;
    }
    pending = true;
    lv_label_set_text(message, "Checking connection...");
    lv_obj_add_state(button, LV_STATE_DISABLED);
}

static void on_create(lv_obj_t *root)
{
    pending = false;
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *title = lv_label_create(root);
    lv_label_set_text(title, "Network Tools v0.1");
    message = lv_label_create(root);
    lv_label_set_text(message, "HTTPS connectivity test (not a speed test)");
    button = lv_button_create(root);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Check connection");
    lv_obj_center(caption);
    lv_obj_add_event_cb(button, start, LV_EVENT_CLICKED, NULL);
    timer = lv_timer_create(poll, 300, NULL);
}

static void on_destroy(void)
{
    if (timer) { lv_timer_delete(timer); timer = NULL; }
    if (pending) os_http_stop();
    pending = false;
    message = NULL;
    button = NULL;
}

static const aether_app_t APP = {.api = AETHER_API, .on_create = on_create, .on_destroy = on_destroy};
AETHER_APP(APP)
