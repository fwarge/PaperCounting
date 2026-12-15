/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file screen_page.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief TJC 串口屏显示命令和文本格式化。
 *
 * Processing flow:
 *
 * Step 1: 对外提供串口屏页面初始化接口。
 * Step 2: 对外提供文本、频率和纸张数显示接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __SCREEN_PAGE_H__
#define __SCREEN_PAGE_H__

#include "main.h"

/**
 * @brief 初始化串口屏页面层。
 *
 * Step 1: 初始化 UART2 驱动。
 * Step 2: 准备后续串口屏显示命令发送。
 *
 * @return 无。
 */
void screen_page_init(void);

/**
 * @brief 显示请先校准提示。
 *
 * Step 1: 选择预置 GB2312 文本。
 * Step 2: 发送到 t0 文本控件。
 *
 * @return 无。
 */
void screen_page_show_need_calibration(void);

/**
 * @brief 显示正在测量提示。
 *
 * Step 1: 选择预置 GB2312 文本。
 * Step 2: 发送到 t0 文本控件。
 *
 * @return 无。
 */
void screen_page_show_measuring(void);

/**
 * @brief 显示当前测得的纸张数。
 *
 * Step 1: 发送当前纸张数前缀文本。
 * Step 2: 发送纸张数十进制字符并补齐帧尾。
 *
 * @param paper_count 当前纸张数。
 * @return 无。
 */
void screen_page_show_paper_count(uint8_t paper_count);

/**
 * @brief 显示校准模式下选中的纸张数。
 *
 * Step 1: 发送校准纸张数前缀文本。
 * Step 2: 发送纸张数十进制字符并补齐帧尾。
 *
 * @param paper_count 当前校准纸张数。
 * @return 无。
 */
void screen_page_show_cal_paper_count(uint8_t paper_count);

/**
 * @brief 显示校准点测得的频率。
 *
 * Step 1: 将 Hz 拆成 kHz 整数和三位小数。
 * Step 2: 发送到 t1 文本控件。
 *
 * @param freq_hz 校准测得频率，单位 Hz。
 * @return 无。
 */
void screen_page_show_calibration_frequency(uint32_t freq_hz);

/**
 * @brief 显示普通测量得到的频率。
 *
 * Step 1: 将 Hz 拆成 kHz 整数和三位小数。
 * Step 2: 发送到 t2 文本控件。
 *
 * @param freq_hz 测量频率，单位 Hz。
 * @return 无。
 */
void screen_page_show_measurement_frequency(uint32_t freq_hz);

#endif
