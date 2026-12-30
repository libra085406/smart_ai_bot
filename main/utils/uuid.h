#pragma once

#include <stddef.h>

/**
 * @brief 生成 UUID v4 字符串
 * @param out  输出缓冲区，大小至少为 37 字节（36 字符 + '\0'）
 * @param size 缓冲区大小
 * @return int 成功返回 0，缓冲区不足返回 -1
 */
int generate_uuid_v4(char *out, size_t size);