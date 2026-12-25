#include "webchat.h"
#include "webchat_runtime.h"
#include "webchat_remote.h"

esp_err_t webchat_pair_begin(char *url, size_t capacity)
{
    (void)url;
    (void)capacity;
    return ESP_ERR_INVALID_STATE;
}

void webchat_pair_end(void)
{
}

esp_err_t webchat_client_count(size_t *count)
{
    if (!count) {
        return ESP_ERR_INVALID_ARG;
    }

    void webchat_remote_start(void) {}
    void webchat_remote_stop(void) {}
    void webchat_remote_poll(void) {}
    webchat_remote_status_t webchat_remote_status(void) { return WEBCHAT_REMOTE_DISABLED; }
    size_t webchat_remote_phone_count(void) { return 0; }
    esp_err_t webchat_remote_pair_begin(char *url, size_t capacity)
    {
        (void)url;
        (void)capacity;
        return ESP_ERR_NOT_SUPPORTED;
    }
    esp_err_t webchat_remote_send_message(const char *text, bool outgoing)
    {
        (void)text;
        (void)outgoing;
        return ESP_ERR_NOT_SUPPORTED;
    }
    *count = 0;
    return ESP_OK;
}
