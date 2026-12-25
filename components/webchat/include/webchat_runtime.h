#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"
/* Call only from an explicit, user-authorized pairing screen. */
esp_err_t webchat_pair_begin(char *url, size_t capacity);
void webchat_pair_end(void);
/* Safe for a periodic UI tick; shuts down when IP is lost. */
void webchat_pair_poll(void);
bool webchat_mesh_ready(void);
