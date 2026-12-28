#pragma once

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

// 屏幕竖屏显示分辨率
#define LCD_H_RES 240 // 水平分辨率（宽：240 像素）
#define LCD_V_RES 320 // 垂直分辨率（高：320 像素）

extern esp_lcd_panel_handle_t panel_handle;
extern esp_lcd_panel_io_handle_t io_handle;

/**
 * @brief 初始化 SPI 总线、ST7789 LCD 面板驱动、背光控制及 DMA 刷新缓冲区
 */
void bsp_lcd_init(void);