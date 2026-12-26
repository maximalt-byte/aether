#pragma once
#include <stdbool.h>
#include "esp_err.h"

/* Only call after the rid_link owner has fully stopped and released SDIO.
 * Caller owns power/reset sequencing. This adapter never flashes the C6. */
esp_err_t factory_c6_hosted_start(bool sdio_exclusive);
void factory_c6_hosted_stop(void);
bool factory_c6_hosted_ready(void);
