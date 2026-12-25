#include "webchat_pair_ui.h"
#include "webchat_runtime.h"
#include "os_codeview.h"

esp_err_t webchat_show_pair_qr(void)
{
    char url[128];
    esp_err_t err = webchat_pair_begin(url, sizeof(url));
    if (err != ESP_OK) return err;
    /* The QR renderer copies the payload into its own view. */
    os_codeview_show(url, "Mobile chat", "Scan on the same local network");
    return ESP_OK;
}
