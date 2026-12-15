/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file measure_freq.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief T0/T1 闸门测频驱动。
 *
 * Processing flow:
 *
 * Step 1: 对外提供 T0/T1 测频驱动初始化接口。
 * Step 2: 对外提供延时和滤波测频接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __MEASURE_FREQ_H__
#define __MEASURE_FREQ_H__

#include "main.h"

/**
 * @brief 初始化 T0/T1 闸门测频驱动。
 *
 * Step 1: 配置 T0 为外部脉冲计数器。
 * Step 2: 配置 T1 为 1T 定时器，并打开 T0 溢出中断。
 *
 * @return 无。
 */
void measure_freq_init(void);

/**
 * @brief 使用 Timer1 产生毫秒级阻塞延时。
 *
 * Step 1: 每次等待 Timer1 产生 1ms 标志。
 * Step 2: 重复 ms 次形成指定延时。
 *
 * @param ms 延时毫秒数。
 * @return 无。
 */
void measure_freq_delay_ms(uint16_t ms);

/**
 * @brief 多次测频后滤波得到频率值。
 *
 * Step 1: 连续采集多个单次闸门频率。
 * Step 2: 排序后取中间三点平均。
 *
 * @return uint32_t 滤波后的频率，单位 Hz。
 */
uint32_t measure_freq_measure_filtered_hz(void);

#endif
