#include "webchat_lifecycle.h"
#include "webchat_runtime.h"
#include "webchat_bridge.h"
#include "os_codeview.h"
#include "svc_net.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdbool.h>

static lv_timer_t *timer;
static bool paired;
static const char *TAG = "webchat_lifecycle";

static void network_tick(lv_timer_t *t)
{
    (void)t;
    webchat_pair_poll();
    net_status_t net;
    svc_net_get(&net);
    if (!net.connected || !net.ip[0]) {
        if (paired) webchat_pair_end();
        paired = false;
        return;
    }
    if (paired) {
        webchat_bridge_tick();
        return;
    }
    char url[128];
    esp_err_t err = webchat_pair_begin(url, sizeof(url));
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "HTTP pairing unavailable: %d", (int)err);
        return;
    }
    paired = true;
    os_codeview_show(url, "Aether Chat", "Scan on the same local network");
}

void webchat_lifecycle_start(void)
{
    if (!timer) timer = lv_timer_create(network_tick, 1000, NULL);
}

void webchat_lifecycle_stop(void)
{
    if (timer) { lv_timer_delete(timer); timer = NULL; }
    webchat_pair_end();
    paired = false;
}
