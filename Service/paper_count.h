/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file paper_count.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief 纸张计数业务、校准表和 EEPROM 保存流程。
 *
 * Processing flow:
 *
 * Step 1: 对外提供纸张计数业务初始化接口。
 * Step 2: 对外提供屏幕命令处理接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __PAPER_COUNT_H__
#define __PAPER_COUNT_H__

#include "main.h"
#include "screen_protocol.h"

/**
 * @brief 初始化纸张计数业务。
 *
 * Step 1: 初始化测频驱动，并尝试从 EEPROM 加载校准表。
 * Step 2: 加载失败时清空校准表，并恢复测量模式。
 *
 * @return 无。
 */
void paper_count_init(void);

/**
 * @brief 处理串口屏解析后的业务命令。
 *
 * Step 1: 根据命令切换校准模式、录入校准点或触发测量。
 * Step 2: 必要时保存校准表，并调用页面层更新显示。
 *
 * @param cmd 串口屏解析后的逻辑命令指针。
 * @return 无。
 */
void paper_count_handle_command(screen_cmd_t *cmd);

#endif
