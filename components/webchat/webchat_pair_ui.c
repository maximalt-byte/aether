#include "webchat_pair_ui.h"
#include "webchat_runtime.h"
#include "webchat_remote.h"
#include "os_codeview.h"

esp_err_t webchat_show_pair_qr(const char *title, const char *caption)
{
    char url[128];
    esp_err_t err = webchat_pair_begin(url, sizeof(url));
    if (err != ESP_OK) return err;
    /* The QR renderer copies the payload into its own view. */
    os_codeview_show(url, title, caption);
    return ESP_OK;
}

esp_err_t webchat_show_remote_pair_qr(const char *title, const char *caption)
{
    char url[160];
    esp_err_t err = webchat_remote_pair_begin(url, sizeof(url));
    if (err != ESP_OK) return err;
    os_codeview_show(url, title, caption);
    return ESP_OK;
}
