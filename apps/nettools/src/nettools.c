#include "aether/app.h"
#include "os_http.h"
#include <stdio.h>
#include <stdint.h>

static lv_obj_t *message;
static lv_obj_t *button;
static lv_timer_t *timer;
static bool pending;
static uint32_t started_ms;

static void poll(lv_timer_t *t)
{
    (void)t;
    if (!pending) return;
    os_http_t r = {.size = sizeof(r)};
    bool ok = os_http_result(&r);
    if (!ok && r.state == OS_HTTP_BUSY) return;
    uint32_t elapsed = lv_tick_elaps(started_ms);
    char buf[180];
    if (ok) {
        snprintf(buf, sizeof(buf), "HTTPS OK (HTTP %d)\nTotal request: %lu ms\nReceived: %lu bytes\nDNS + TLS + transfer included; not ICMP ping.",
                 r.status, (unsigned long)elapsed, (unsigned long)r.len);
    } else {
        snprintf(buf, sizeof(buf), "HTTPS failed (state %d, HTTP %d)\nAfter %lu ms\nDNS status cannot be isolated.",
                 (int)r.state, r.status, (unsigned long)elapsed);
    }
    lv_label_set_text(message, buf);
    os_http_stop();
    pending = false;
    lv_obj_remove_state(button, LV_STATE_DISABLED);
}

static void start(lv_event_t *e)
{
    (void)e;
    if (pending) return;
    started_ms = lv_tick_get();
    if (!os_http_get("https://<scrubbed-url-domain>", 4096)) {
        lv_label_set_text(message, "HTTPS request could not start (offline or API error)");
        return;
    }
    pending = true;
    lv_label_set_text(message, "Checking HTTPS connectivity...");
    lv_obj_add_state(button, LV_STATE_DISABLED);
}

static void on_create(lv_obj_t *root)
{
    pending = false;
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(root, 10, 0);
    lv_obj_t *title = lv_label_create(root);
    lv_label_set_text(title, "Network Tools v0.2");
    message = lv_label_create(root);
    lv_obj_set_width(message, lv_pct(95));
    lv_label_set_long_mode(message, LV_LABEL_LONG_WRAP);
    lv_label_set_text(message, "HTTPS connection and total request timing");
    button = lv_button_create(root);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Run HTTPS check");
    lv_obj_center(caption);
    lv_obj_add_event_cb(button, start, LV_EVENT_CLICKED, NULL);
    lv_obj_t *limitations = lv_label_create(root);
    lv_obj_set_width(limitations, lv_pct(95));
    lv_label_set_long_mode(limitations, LV_LABEL_LONG_WRAP);
    lv_label_set_text(limitations, "Ping (ICMP): unavailable\nDNS-only lookup: unavailable\nLAN scanner: unavailable\nUpload/download speed test: unavailable\nRequires additional Aether SDK APIs.");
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
