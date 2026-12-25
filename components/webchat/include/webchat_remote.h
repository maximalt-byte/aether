#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

typedef enum {
    WEBCHAT_REMOTE_DISABLED = 0,
    WEBCHAT_REMOTE_CONNECTING,
    WEBCHAT_REMOTE_CONNECTED,
    WEBCHAT_REMOTE_ERROR,
} webchat_remote_status_t;

void webchat_remote_start(void);
void webchat_remote_stop(void);
void webchat_remote_poll(void);
webchat_remote_status_t webchat_remote_status(void);
size_t webchat_remote_phone_count(void);
esp_err_t webchat_remote_pair_begin(char *url, size_t capacity);
esp_err_t webchat_remote_send_message(const char *text, bool outgoing);
