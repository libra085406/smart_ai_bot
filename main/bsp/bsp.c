#include "bsp.h"
#include "uuid.h"
#include "nvs_settings.h"
#include "bsp_wifi.h"
#include "bsp_config.h"
#include "cJSON.h"

#include <stdio.h>
#include "esp_mac.h"
#include "esp_log.h"

static const char *TAG = "bsp";

static char s_mac_str[18] = {0};
static char s_uuid_str[37] = {0};

const char *bsp_get_mac(void)
{
    if (s_mac_str[0] != '\0')
    {
        return s_mac_str;
    }

    uint8_t mac[6] = {0};
    esp_err_t err = esp_read_mac(mac, ESP_MAC_WIFI_STA);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to read MAC: %s", esp_err_to_name(err));
        return "";
    }

    snprintf(s_mac_str, sizeof(s_mac_str),
             "%02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    ESP_LOGI(TAG, "MAC: %s", s_mac_str);
    return s_mac_str;
}

const char *bsp_get_uuid(void)
{
    if (s_uuid_str[0] != '\0')
    {
        return s_uuid_str;
    }

    if (nvs_settings_get_str("uuid", s_uuid_str, sizeof(s_uuid_str)) == ESP_OK)
    {
        ESP_LOGI(TAG, "Loaded UUID from NVS: %s", s_uuid_str);
        return s_uuid_str;
    }

    generate_uuid_v4(s_uuid_str, sizeof(s_uuid_str));
    esp_err_t err = nvs_settings_set_str("uuid", s_uuid_str);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "Failed to save UUID to NVS: %s", esp_err_to_name(err));
    }
    else
    {
        ESP_LOGI(TAG, "Generated & saved UUID: %s", s_uuid_str);
    }

    return s_uuid_str;
}

char *bsp_build_system_info_json(void)
{
    // 局部结构体，只在当前函数内存活，不用全局
    bsp_wifi_info_t wifi_info = {0};
    bsp_wifi_get_info(&wifi_info);

    cJSON *application = cJSON_CreateObject();
    cJSON_AddStringToObject(application, "version", APP_VERSION);
    cJSON_AddStringToObject(application, "elf_sha256", "c8a8ecb6d6fbcda682494d9675cd1ead240ecf38bdde75282a42365a0e396033");

    cJSON *board = cJSON_CreateObject();
    cJSON_AddStringToObject(board, "type", BOARD_TYPE);
    cJSON_AddStringToObject(board, "name", APP_USER_AGENT);
    cJSON_AddStringToObject(board, "ssid", wifi_info.ssid);
    cJSON_AddNumberToObject(board, "rssi", wifi_info.rssi);
    cJSON_AddNumberToObject(board, "channel", wifi_info.channel);
    cJSON_AddStringToObject(board, "ip", wifi_info.ip);
    cJSON_AddStringToObject(board, "mac", bsp_get_mac());

    cJSON *root = cJSON_CreateObject();
    cJSON_AddItemToObject(root, "application", application);
    cJSON_AddItemToObject(root, "board", board);

    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return json_str; // 返回给 ota.c，发完请求后由 ota.c 调用 cJSON_free(json_str) 释放
}