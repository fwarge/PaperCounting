/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file screen_protocol.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief 串口屏原始命令到逻辑命令的解析。
 *
 * Processing flow:
 *
 * Step 1: 定义屏幕协议解析后的逻辑命令。
 * Step 2: 对外提供获取一条有效逻辑命令的接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __SCREEN_PROTOCOL_H__
#define __SCREEN_PROTOCOL_H__

#include "main.h"

/* 逻辑命令：当前没有可处理命令。 */
#define SCREEN_CMD_NONE              0U

/* 逻辑命令：进入校准模式。 */
#define SCREEN_CMD_ENTER_CAL         1U

/* 逻辑命令：执行一次测量。 */
#define SCREEN_CMD_MEASURE           2U

/* 逻辑命令：显示校准模式下的纸张数。 */
#define SCREEN_CMD_SHOW_CAL_COUNT    3U

/* 逻辑命令：录入一个校准点。 */
#define SCREEN_CMD_RECORD_CAL_POINT  4U

/* 串口屏解析后的逻辑命令。 */
typedef struct
{
	/* 命令类型，取值为 SCREEN_CMD_xxx。 */
	uint8_t type;

	/* 命令携带的纸张数，未使用时为 0。 */
	uint8_t paper_count;
} screen_cmd_t;

/**
 * @brief 从 UART2 接收缓冲解析一条逻辑命令。
 *
 * Step 1: 读取串口屏发来的原始字节，并识别命令类型。
 * Step 2: 对 BCD 纸张数命令做合法性检查。
 *
 * @param cmd 串口屏解析后的逻辑命令指针。
 * @return bit 1 表示成功获取命令，0 表示当前无命令。
 */
bit screen_protocol_get_command(screen_cmd_t *cmd);

#endif
