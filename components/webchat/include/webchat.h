#pragma once
#include "esp_err.h"
/* Explicit opt-in only. Caller must show the returned QR URL locally. */
esp_err_t webchat_start(char *pair_url, unsigned capacity, const char *ipv4);
void webchat_stop(void);
