#pragma once

#include <stddef.h>
#include "esp_err.h"

/**
 * @brief 初始化 NVS（包含分区满/版本不兼容时的自动擦除重初始化）
 */
esp_err_t nvs_settings_init(void);

/**
 * @brief 从指定命名空间读取字符串
 * @param key     键名（如 "uuid"）
 * @param out     输出缓冲区
 * @param max_len 缓冲区大小（包含 '\0'）
 */
esp_err_t nvs_settings_get_str(const char *key, char *out, size_t max_len);

/**
 * @brief 向指定命名空间写入字符串并自动 commit
 */
esp_err_t nvs_settings_set_str(const char *key, const char *value);