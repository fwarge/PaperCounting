/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file screen_protocol.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief 串口屏原始命令到逻辑命令的解析。
 *
 * Processing flow:
 *
 * Step 1: 从 UART2 获取串口屏原始命令字节。
 * Step 2: 转换为业务层使用的逻辑命令结构。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "screen_protocol.h"
#include "uart2.h"

/* 串口屏原始命令：进入校准模式。 */
#define RAW_CMD_ENTER_CAL     0x00

/* 串口屏原始命令：执行一次测量。 */
#define RAW_CMD_MEASURE       0xAA

/* 串口屏原始命令：录入 1 张校准点的最小 BCD 值。 */
#define RAW_CMD_CAL_MIN       0x01

/* 串口屏原始命令：录入 30 张校准点的最大 BCD 值。 */
#define RAW_CMD_CAL_MAX       0x30

/* 串口屏原始命令：显示 1 张校准纸张数的最小值。 */
#define RAW_CMD_SHOW_MIN      0x41

/* 串口屏原始命令：显示 30 张校准纸张数的最大值。 */
#define RAW_CMD_SHOW_MAX      0x70

/* 显示命令转录入命令时需要减去的偏移值。 */
#define RAW_CMD_SHOW_OFFSET   0x40

/* 业务允许的最小纸张数。 */
#define PAPER_COUNT_MIN       1U

/* 业务允许的最大纸张数。 */
#define PAPER_COUNT_MAX       30U

/* BCD 个位掩码。 */
#define BCD_LOW_MASK          0x0F

/* 单个 BCD 数字允许的最大值。 */
#define BCD_DIGIT_MAX         0x09

/**
 * @brief 将 1 字节 BCD 数转换为十进制数。
 *
 * Step 1: 高 4 位按十位处理。
 * Step 2: 低 4 位按个位处理，并合成为十进制值。
 *
 * @param bcd_byte BCD 编码字节。
 * @return uint8_t 转换后的十进制数。
 */
static uint8_t bcd2dec(uint8_t bcd_byte)
{
	return (uint8_t)((bcd_byte >> 4) * 10U + (bcd_byte & 0x0F));
}

/**
 * @brief 检查原始命令的个位 BCD 是否合法。
 *
 * Step 1: 取原始命令的低 4 位。
 * Step 2: 判断低 4 位是否在 0 到 9 范围内。
 *
 * @param cmd 串口屏原始命令字节。
 * @return bit 1 表示 BCD 合法，0 表示非法。
 */
static bit is_valid_bcd_cmd(uint8_t cmd)
{
	/* 低 4 位必须小于等于 9，保证个位 BCD 合法。 */
	return (bit)((cmd & BCD_LOW_MASK) <= BCD_DIGIT_MAX);
}

/**
 * @brief 检查纸张数是否在业务允许范围内。
 *
 * Step 1: 判断纸张数是否不小于最小值。
 * Step 2: 判断纸张数是否不大于最大值。
 *
 * @param count 纸张数。
 * @return bit 1 表示纸张数合法，0 表示超出范围。
 */
static bit is_valid_paper_count(uint8_t count)
{
	return (bit)((count >= PAPER_COUNT_MIN) && (count <= PAPER_COUNT_MAX));
}

/**
 * @brief 从 UART2 接收缓冲解析一条逻辑命令。
 *
 * Step 1: 读取串口屏发来的原始字节，并识别命令类型。
 * Step 2: 对 BCD 纸张数命令做合法性检查。
 *
 * @param cmd 串口屏解析后的逻辑命令指针。
 * @return bit 1 表示成功获取命令，0 表示当前无命令。
 */
bit screen_protocol_get_command(screen_cmd_t *cmd)
{
	uint8_t raw;
	uint8_t count;

	while (uart2_get_byte(&raw))
	{
		cmd->type = SCREEN_CMD_NONE;
		cmd->paper_count = 0;

		/* 条件：收到进入校准模式的原始命令。 */
		if (raw == RAW_CMD_ENTER_CAL)
		{
			cmd->type = SCREEN_CMD_ENTER_CAL;
			return 1;
		}

		/* 条件：收到执行测量的原始命令。 */
		if (raw == RAW_CMD_MEASURE)
		{
			cmd->type = SCREEN_CMD_MEASURE;
			return 1;
		}

		/* 0x41~0x70 是显示纸张数的 BCD 命令区间。 */
		/* 条件：收到显示校准纸张数的原始 BCD 命令。 */
		if ((raw >= RAW_CMD_SHOW_MIN) &&
			(raw <= RAW_CMD_SHOW_MAX) &&
			is_valid_bcd_cmd(raw))
		{
			count = bcd2dec((uint8_t)(raw - RAW_CMD_SHOW_OFFSET));

			/* 条件：显示命令携带的纸张数在允许范围内。 */
			if (is_valid_paper_count(count))
			{
				cmd->type = SCREEN_CMD_SHOW_CAL_COUNT;
				cmd->paper_count = count;
				return 1;
			}
		}

		/* 0x01~0x30 是录入校准点的 BCD 命令区间。 */
		/* 条件：收到录入校准点的原始 BCD 命令。 */
		if ((raw >= RAW_CMD_CAL_MIN) &&
			(raw <= RAW_CMD_CAL_MAX) &&
			is_valid_bcd_cmd(raw))
		{
			count = bcd2dec(raw);

			/* 条件：录入命令携带的纸张数在允许范围内。 */
			if (is_valid_paper_count(count))
			{
				cmd->type = SCREEN_CMD_RECORD_CAL_POINT;
				cmd->paper_count = count;
				return 1;
			}
		}
	}

	return 0;
}
