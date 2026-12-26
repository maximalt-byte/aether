#include "factory_c6_hosted.h"
#include "esp_hosted.h"
#include "esp_log.h"

static const char *TAG = "factory_c6_hosted";
static bool s_initialized;
static bool s_ready;

esp_err_t factory_c6_hosted_start(bool sdio_exclusive)
{
    if (s_ready) return ESP_OK;
    /* Never initialize a second SDIO host while rid_link owns the slot. */
    if (!sdio_exclusive || s_initialized) return ESP_ERR_INVALID_STATE;
    if (esp_hosted_init() != 0) {
        ESP_LOGW(TAG, "ESP-Hosted init failed; C6 unchanged");
        return ESP_FAIL;
    }
    s_initialized = true;
    if (esp_hosted_connect_to_slave() != 0) {
        ESP_LOGW(TAG, "ESP-Hosted RPC handshake failed; C6 unchanged");
        factory_c6_hosted_stop();
        return ESP_FAIL;
    }
    s_ready = true;
    ESP_LOGI(TAG, "ESP-Hosted transport ready (Wi-Fi/BLE services not started)");
    return ESP_OK;
}

void factory_c6_hosted_stop(void)
{
    if (s_initialized) {
        esp_hosted_deinit();
    }
    s_initialized = false;
    s_ready = false;
}

bool factory_c6_hosted_ready(void)
{
    return s_ready;
}
