#include "webchat.h"
#include "webchat_runtime.h"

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
    *count = 0;
    return ESP_OK;
}
