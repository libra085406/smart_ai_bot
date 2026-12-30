#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef struct
{
    char ws_url[128];
    char ws_token[64];
    bool has_activation;
    char activation_code[16];
    char activation_message[64];
} ota_result_t;

/**
 * @brief 向小智后台发起 OTA 自检，获取 WebSocket 连接参数或激活码
 */
esp_err_t ota_check_version(ota_result_t *result);