#include "nvs_settings.h"
#include "nvs_flash.h"
#include "nvs.h"

#define NVS_NAMESPACE "smart_bot"

static nvs_handle_t s_handle = 0;

esp_err_t nvs_settings_init(void)
{
    if (s_handle != 0)
    {
        return ESP_OK; // 防止重复初始化导致句柄泄漏
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        err = nvs_flash_erase();
        if (err != ESP_OK)
        {
            return err;
        }
        err = nvs_flash_init();
    }
    if (err != ESP_OK)
    {
        return err;
    }

    return nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_handle);
}

esp_err_t nvs_settings_get_str(const char *key, char *out, size_t max_len)
{
    if (!key || !out || max_len == 0)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_handle == 0)
    {
        return ESP_ERR_INVALID_STATE; // 防止忘记调 init
    }

    size_t len = max_len;
    esp_err_t err = nvs_get_str(s_handle, key, out, &len);
    if (err != ESP_OK)
    {
        out[0] = '\0'; // 读取失败时清空首字节，防止调用方误用脏数据
    }
    return err;
}

esp_err_t nvs_settings_set_str(const char *key, const char *value)
{
    if (!key || !value)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_handle == 0)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = nvs_set_str(s_handle, key, value);
    if (err == ESP_OK)
    {
        err = nvs_commit(s_handle);
    }
    return err;
}