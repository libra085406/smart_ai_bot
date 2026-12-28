#pragma once

#include "esp_err.h"

esp_err_t ui_display_lvgl_init(void);

void ui_display_lvgl_test(void);

void ui_show_qrcode(const char *url);