#pragma once

/**
 * @brief 清除 NVS 中保存的 Wi-Fi 配网信息并重启设备（恢复出厂网络配置）
 */
void bsp_wifi_reset(void);

/**
 * @brief 初始化 Wi-Fi 及 BLE 蓝牙配网模块（阻塞等待直到成功联网）
 */
void bsp_wifi_init(void);