/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file uart2.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief UART2 字节收发、接收缓冲和中断驱动。
 *
 * Processing flow:
 *
 * Step 1: 对外提供 UART2 初始化和字节发送接口。
 * Step 2: 对外提供从接收缓冲读取字节的接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __UART2_H__
#define __UART2_H__

#include "main.h"

/**
 * @brief 初始化 UART2 和接收中断。
 *
 * Step 1: 配置 UART2 引脚、模式和 Timer2 波特率。
 * Step 2: 清空接收缓冲，并打开 UART2 中断。
 *
 * @return 无。
 */
void uart2_init(void);

/**
 * @brief 通过 UART2 发送 1 字节。
 *
 * Step 1: 写入 S2BUF 启动发送。
 * Step 2: 等待发送完成标志或超时退出。
 *
 * @param dat 要发送的字节。
 * @return 无。
 */
void uart2_send_byte(uint8_t dat);

/**
 * @brief 从 UART2 接收缓冲读取 1 字节。
 *
 * Step 1: 临时关中断，检查环形缓冲是否有数据。
 * Step 2: 有数据时取出并移动尾指针，最后恢复中断状态。
 *
 * @param dat 接收字节输出指针。
 * @return bit 1 表示读到数据，0 表示缓冲为空。
 */
bit uart2_get_byte(uint8_t *dat);

#endif
