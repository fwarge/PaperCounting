/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file main.c
 *
 * @par dependencies
 * - main.h
 * - measure_freq.h
 * - paper_count.h
 * - screen_page.h
 * - screen_protocol.h
 *
 * @author CY
 * @brief 应用入口，初始化模块并分发屏幕命令。
 *
 * Processing flow:
 *
 * Step 1: 初始化业务层和串口屏显示层。
 * Step 2: 主循环读取屏幕命令，并交给业务层处理。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "main.h"
#include "paper_count.h"
#include "screen_page.h"
#include "screen_protocol.h"


void main(void)
{
	screen_cmd_t cmd;

	paper_count_init();
	screen_page_init();

	while (1)
	{
		/* 读取屏幕命令。 */
		while (1 == screen_protocol_get_command(&cmd))
		{
			/* 处理屏幕命令。 */
			paper_count_handle_command(&cmd);
		}
	}
}
