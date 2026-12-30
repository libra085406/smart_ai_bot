#pragma once

const char *bsp_get_mac(void);

const char *bsp_get_uuid(void);

/**
 * @brief 生成设备上报 JSON 字符串（包含 application 和 board 字段）
 * @note  调用方使用完毕后需调用 free() 释放内存
 */
char *bsp_build_system_info_json(void);