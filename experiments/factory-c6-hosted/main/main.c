/* Isolated factory C6 ESP-Hosted probe. Never flash the C6. */
#include "esp_log.h"
#include "esp_err.h"
#include "esp_hosted.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "nvs_flash.h"

static const char *TAG = "factory_c6_probe";

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS unavailable: %s", esp_err_to_name(err));
        return;
    }
    err = esp_netif_init();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "netif unavailable: %s", esp_err_to_name(err));
        return;
    }
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "event loop unavailable: %s", esp_err_to_name(err));
        return;
    }
    /* The board SDIO pins and C6 power/reset wiring must be configured in
     * sdkconfig before flashing this P4-only diagnostic image. */
    if (esp_hosted_init() != 0) {
        ESP_LOGE(TAG, "ESP-Hosted init failed; factory C6 untouched");
        return;
    }
    if (esp_hosted_connect_to_slave() != 0) {
        ESP_LOGE(TAG, "ESP-Hosted handshake failed; factory C6 untouched");
        return;
    }
    ESP_LOGI(TAG, "ESP-Hosted transport handshake OK; Wi-Fi/BLE not yet enabled");
    /* No OTA, no Wi-Fi credentials, no BLE pairing, no concurrent rid_link. */
}
