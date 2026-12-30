#include "uuid.h"

#include <stdint.h>
#include <stdio.h>
#include "esp_random.h"
#include "esp_log.h"

#define TAG "uuid"

int generate_uuid_v4(char *out, size_t size)
{
    if (out == NULL || size < 37)
    {
        ESP_LOGE(TAG, "无效的输出缓冲区!");
        return -1;
    }

    uint8_t bytes[16];

    // ESP-IDF 硬件真随机数生成器（需开启 Wi-Fi/BT 或调用 bootloader_random_enable）
    esp_fill_random(bytes, sizeof(bytes));

    // 按 RFC 4122 设置版本号 (Version 4: 0100xxxx)
    bytes[6] = (bytes[6] & 0x0F) | 0x40;
    // 设置变体号 (Variant 1: 10xxxxxx)
    bytes[8] = (bytes[8] & 0x3F) | 0x80;

    snprintf(out, size,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             bytes[0], bytes[1], bytes[2], bytes[3],
             bytes[4], bytes[5], bytes[6], bytes[7],
             bytes[8], bytes[9], bytes[10], bytes[11],
             bytes[12], bytes[13], bytes[14], bytes[15]);

    return 0;
}