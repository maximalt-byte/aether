#pragma once
#include "esp_err.h"
/* Must be called from the Aether LVGL/UI thread following an explicit tap. */
esp_err_t webchat_show_pair_qr(const char *title, const char *caption);
esp_err_t webchat_show_remote_pair_qr(const char *title, const char *caption);
