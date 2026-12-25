#include "webchat_lifecycle.h"
#include "webchat_runtime.h"
#include "webchat_bridge.h"
#include "webchat_remote.h"
#include "lvgl.h"

static lv_timer_t *timer;

static void network_tick(lv_timer_t *t)
{
    (void)t;
    webchat_pair_poll();
    webchat_remote_poll();
    webchat_bridge_tick();
}

void webchat_lifecycle_start(void)
{
    if (!timer) {
        timer = lv_timer_create(network_tick, 1000, NULL);
    }
}

void webchat_lifecycle_stop(void)
{
    if (timer) {
        lv_timer_delete(timer);
        timer = NULL;
    }
    webchat_pair_end();
    webchat_remote_stop();
}
