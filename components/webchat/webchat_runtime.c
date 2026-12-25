#include "webchat_runtime.h"
#include "webchat.h"
#include "svc_net.h"
#include "svc_mesh.h"
#include <string.h>

static bool active;
static char paired_ip[16];

esp_err_t webchat_pair_begin(char *url, size_t capacity)
{
    if (!url || !capacity || active) {
        return ESP_ERR_INVALID_ARG;
    }
    net_status_t net;
    svc_net_get(&net);
    if (!net.connected || !net.ip[0]) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t result = webchat_start(url, (unsigned)capacity, net.ip);
    if (result == ESP_OK) {
        memcpy(paired_ip, net.ip, sizeof(paired_ip));
        paired_ip[sizeof(paired_ip)-1] = 0;
        active = true;
    }
    return result;
}

void webchat_pair_end(void)
{
    webchat_stop();
    active = false;
    memset(paired_ip, 0, sizeof(paired_ip));
}

void webchat_pair_poll(void)
{
    if (!active) {
        return;
    }
    net_status_t net;
    svc_net_get(&net);
    if (!net.connected || strcmp(net.ip, paired_ip) != 0 || webchat_pair_expired()) {
        webchat_pair_end();
    }
}

bool webchat_mesh_ready(void)
{
    svc_mesh_stats_t stats;
    memset(&stats, 0, sizeof(stats));
    svc_mesh_stats(&stats);
    /* Never infer the installed radio from the board name. */
    return svc_mesh_running() && stats.configured && stats.radio &&
           (strcmp(stats.radio, "SX1262") == 0 || strcmp(stats.radio, "LR2021") == 0);
}
