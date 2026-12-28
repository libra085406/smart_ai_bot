#include "ui_display.h"
#include "bsp_lcd.h"

#include "esp_log.h"
#include "lv_demos.h"
#include "esp_check.h"
#include "esp_lvgl_port.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "driver/i2c_master.h"

#define TAG "ui_display"
#define LCD_DRAW_BUFF_HEIGHT 10

static lv_display_t *lvgl_disp = NULL;

esp_err_t ui_display_lvgl_init(void)
{
    bsp_lcd_init();

    /* Initialize LVGL */
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,       /* LVGL task priority */
        .task_stack = 6144,       /* LVGL task stack size */
        .task_affinity = -1,      /* LVGL task pinned to core (-1 is no affinity) */
        .task_max_sleep_ms = 500, /* Maximum sleep in LVGL task */
        .timer_period_ms = 5      /* LVGL timer tick period in ms */
    };
    ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl_cfg), TAG, "LVGL port initialization failed");
    uint32_t buff_size = LCD_H_RES * LCD_DRAW_BUFF_HEIGHT;

    /* Add LCD screen */
    ESP_LOGD(TAG, "Add LCD screen");
    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = buff_size,
        .double_buffer = true,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            .swap_xy = false, // 关闭 XY 交换，恢复原生 240x320 竖屏
            .mirror_x = true, // 修正左右镜像
            .mirror_y = true, // 修正上下倒置
        },
        .flags = {
            .buff_dma = true,
            .buff_spiram = false,
            .direct_mode = false,
            .swap_bytes = true,
        }};
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);
    ESP_RETURN_ON_FALSE(lvgl_disp != NULL, ESP_FAIL, TAG, "Add display failed");

    return ESP_OK;
}

void ui_display_lvgl_test(void)
{
    lvgl_port_lock(0);
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x003a57), LV_PART_MAIN);
    lv_obj_t *lable = lv_label_create(lv_screen_active());
    lv_label_set_text(lable, "Hello World!");
    lv_obj_set_style_text_color(lv_screen_active(), lv_color_hex(0xffffffff), LV_PART_MAIN);
    lv_obj_align(lable, LV_ALIGN_CENTER, 0, 0);
    lvgl_port_unlock();
}

void ui_show_qrcode(const char *url)
{
    lvgl_port_lock(0);

    lv_obj_t *screen = lv_screen_active();
    lv_obj_clean(screen); // 清掉旧页面，防止和之前的 demo 重叠

    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_flex_main_place(screen, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_cross_place(screen, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_flex_track_place(screen, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_row(screen, 12, 0);

    lv_obj_t *qr = lv_qrcode_create(screen);
    lv_qrcode_set_size(qr, 150);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());

    lv_obj_set_style_border_color(qr, lv_color_white(), 0);
    lv_obj_set_style_border_width(qr, 8, 0);

    lv_result_t res = lv_qrcode_update(qr, url, strlen(url));
    if (res != LV_RESULT_OK)
    {
        LV_LOG_ERROR("QR code size too small for payload");
    }

    lvgl_port_unlock();
}