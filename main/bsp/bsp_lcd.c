#include "bsp_lcd.h"

#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "driver/spi_master.h"

// 使用 SPI2 外设主机驱动 LCD（部分 ESP32 型号上该总线也支持 Octal 八线模式）
#define LCD_HOST SPI2_HOST

// 每次 SPI DMA 传输发送的像素行数（必须能被屏幕垂直分辨率 240 整除）
// 从 16 改为 40（240 / 40 = 6），单帧 SPI DMA 分块传输次数从 15 次降为 6 次，大幅减少中断与队列调度开销
#define PARALLEL_LINES 40

// ================= LCD 屏幕硬件规格与引脚定义 =================
// SPI 像素时钟频率：从 20MHz 提升至 40MHz（ST7789 标准高速时钟），单帧像素传输耗时直接减半
#define LCD_PIXEL_CLOCK_HZ (40 * 1000 * 1000)
#define LCD_BK_LIGHT_ON_LEVEL 1                       // 背光点亮电平（高电平有效）
#define LCD_BK_LIGHT_OFF_LEVEL !LCD_BK_LIGHT_ON_LEVEL // 背光熄灭电平

#define PIN_NUM_DATA0 48    // SPI 数据输出引脚 (MOSI)
#define PIN_NUM_PCLK 47     // SPI 时钟引脚 (SCLK)
#define PIN_NUM_CS 21       // LCD 片选引脚 (CS)
#define PIN_NUM_DC 45       // 数据/命令选择引脚 (DC)
#define PIN_NUM_RST 16      // 硬件复位引脚 (RST)
#define PIN_NUM_BK_LIGHT 40 // 背光控制引脚 (BLK)

// 屏幕命令/参数位宽
#define LCD_CMD_BITS 8   // LCD 控制命令位宽（8 位）
#define LCD_PARAM_BITS 8 // LCD 命令参数位宽（8 位）

// ST7789 面板驱动操作句柄
esp_lcd_panel_handle_t panel_handle = NULL;
esp_lcd_panel_io_handle_t io_handle = NULL;

void bsp_lcd_init(void)
{
    // 1. 初始化背光控制 GPIO 为推挽输出模式
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << PIN_NUM_BK_LIGHT,
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    // 2. 初始化 SPI2 主机总线（单次最大传输字节数按 PARALLEL_LINES 行 RGB565 数据计算）
    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_NUM_PCLK,
        .mosi_io_num = PIN_NUM_DATA0,
        .miso_io_num = -1, // 仅向屏幕单向写数据，无需 MISO 引脚
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = PARALLEL_LINES * LCD_H_RES * 2 + 8,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // 3. 将 LCD 控制接口挂载到 SPI 总线上（事务队列深度设为 2，配合双缓冲实现流水线传输）
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_NUM_DC,
        .cs_gpio_num = PIN_NUM_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 2,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    // 4. 创建 ST7789 液晶面板驱动实例（RGB 色彩顺序，16 位色深 RGB565）
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));

    // 5. 初始化期间先关闭背光，防止复位和配置寄存器过程中屏幕出现花屏闪烁
    ESP_ERROR_CHECK(gpio_set_level(PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_OFF_LEVEL));

    // 6. 执行硬件复位、初始化面板寄存器并开启显示输出
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    // 7. 保持原生 240x320 竖屏，旋转 180°（XY 同时镜像）以匹配摄像头朝上的安装方向
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_handle, false));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, true));

    // 8. 面板初始化全部就绪后，点亮屏幕背光
    ESP_ERROR_CHECK(gpio_set_level(PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL));
}