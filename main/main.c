#include "bsp/bsp_button.h"
#include "bsp/bsp_wifi.h"
#include "ui/ui_display.h"
#include "app/ota.h"
#include "utils/nvs_settings.h"

#include "esp_log.h"

#define TAG "bsp_main"

static void button_register(void *button_handle, void *usr_data)
{
    int id = (int)usr_data;

    if (id == 1)
    {
        // [场景1：门外访客按门铃] 翻转状态指示灯并播放本地门铃提示音，同时向 MQTT 服务器发布“门铃事件”
        ESP_LOGI(TAG, "前面按键短按：访客按门铃");
    }
    else if (id == 2)
    {
        ESP_LOGI(TAG, "背面按键短按：本地猫眼屏幕预览");
    }
    else if (id == 3)
    {
        // [场景3：背面按键长按] 清除 Wi-Fi 配网信息并重启进入重新配网模式
        ESP_LOGI(TAG, "背面按键长按：重置 Wi-Fi 配网");
        bsp_wifi_reset();
    }
}

void app_main(void)
{
    nvs_settings_init();

    bsp_button_init();
    bsp_button_register_front_callback(BUTTON_SINGLE_CLICK, button_register, (void *)1);
    bsp_button_register_back_callback(BUTTON_SINGLE_CLICK, button_register, (void *)2);
    bsp_button_register_back_callback(BUTTON_LONG_PRESS_START, button_register, (void *)3);

    ui_display_lvgl_init();
    bsp_wifi_init();

    ota_result_t ota_result;
    ota_check_version(&ota_result);
}
