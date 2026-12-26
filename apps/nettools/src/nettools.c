#include "aether/app.h"
#include "os_netdiag.h"
#include "os_input.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *host, *message, *button;
static lv_timer_t *timer;
static bool pending;

static void poll(lv_timer_t *t)
{
    (void)t;
    if (!pending) return;
    os_netdiag_t r = {.size = sizeof(r)};
    if (!os_netdiag_result(&r)) {
        lv_label_set_text(message, "Diagnostic result unavailable");
        pending = false;
        lv_obj_remove_state(button, LV_STATE_DISABLED);
        return;
    }
    if (r.busy) return;
    char buf[256];
    if (r.error || !r.resolved[0]) {
        snprintf(buf, sizeof buf, "DNS/ICMP failed (error %ld)", (long)r.error);
    } else {
        unsigned long sum = 0, count = 0;
        for (unsigned i = 0; i < r.ping_count && i < OS_NETDIAG_RTT_MAX; ++i) {
            if (r.ping_ms[i] >= 0) { sum += (unsigned)r.ping_ms[i]; ++count; }
        }
        unsigned loss = r.sent ? (unsigned)((100UL * (r.sent - (r.received <= r.sent ? r.received : r.sent))) / r.sent) : 0;
        snprintf(buf, sizeof buf, "DNS resolved: %s\nICMP: %lu sent / %lu received\nLoss: %u%%\nAverage RTT: %lu ms",
                 r.resolved, (unsigned long)r.sent, (unsigned long)r.received, loss,
                 count ? sum / count : 0);
    }
    lv_label_set_text(message, buf);
    pending = false;
    lv_obj_remove_state(button, LV_STATE_DISABLED);
    os_netdiag_stop();
}

static void start(lv_event_t *e)
{
    (void)e;
    if (pending) return;
    const char *target = lv_textarea_get_text(host);
    if (!target || !target[0] || strlen(target) >= 96) {
        lv_label_set_text(message, "Enter a hostname or IPv4 address (max 95 characters)");
        return;
    }
    if (!os_netdiag_start(target)) {
        lv_label_set_text(message, "Cannot start DNS/ICMP test (offline or busy)");
        return;
    }
    pending = true;
    lv_label_set_text(message, "Resolving and pinging...");
    lv_obj_add_state(button, LV_STATE_DISABLED);
}

static void on_create(lv_obj_t *root)
{
    pending = false;
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(root, 10, 0);
    lv_obj_t *title = lv_label_create(root);
    lv_label_set_text(title, "Network Tools - DNS + ICMP");
    host = lv_textarea_create(root);
    lv_obj_set_width(host, lv_pct(95));
    lv_textarea_set_one_line(host, true);
    lv_textarea_set_max_length(host, 95);
    lv_textarea_set_placeholder_text(host, "Hostname or IPv4");
    lv_textarea_set_text(host, "example.com");
    os_input_bind(host);
    button = lv_button_create(root);
    lv_obj_t *caption = lv_label_create(button);
    lv_label_set_text(caption, "Run DNS + Ping");
    lv_obj_center(caption);
    lv_obj_add_event_cb(button, start, LV_EVENT_CLICKED, NULL);
    message = lv_label_create(root);
    lv_obj_set_width(message, lv_pct(95));
    lv_label_set_long_mode(message, LV_LABEL_LONG_WRAP);
    lv_label_set_text(message, "Ready. Requires firmware with Network Tools SDK 1.8.");
    timer = lv_timer_create(poll, 250, NULL);
}

static void on_destroy(void)
{
    if (timer) { lv_timer_delete(timer); timer = NULL; }
    os_netdiag_stop();
    pending = false;
    host = message = button = NULL;
}
static const aether_app_t APP = {.api = AETHER_API, .on_create = on_create, .on_destroy = on_destroy};
AETHER_APP(APP)
