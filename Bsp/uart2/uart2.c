/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file uart2.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief UART2 字节收发、接收缓冲和中断驱动。
 *
 * Processing flow:
 *
 * Step 1: 使用 Timer2 产生 UART2 波特率并收发字节。
 * Step 2: 在中断中维护接收缓冲和发送完成标志。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "uart2.h"

/* UART2 接收环形缓冲长度，必须为 2 的整数次幂。 */
#define UART2_RX_BUF_SIZE  16U

/* UART2 接收环形缓冲下标回绕掩码。 */
#define UART2_RX_BUF_MASK  0x0F

/* S2CON 接收中断标志位。 */
#define S2RI_FLAG          0x01

/* S2CON 发送完成中断标志位。 */
#define S2TI_FLAG          0x02

/* UART2 接收环形缓冲，存放串口屏原始命令字节。 */
static volatile uint8_t rx_buf[UART2_RX_BUF_SIZE];

/* UART2 接收缓冲写入位置。 */
static volatile uint8_t rx_head = 0;

/* UART2 接收缓冲读取位置。 */
static volatile uint8_t rx_tail = 0;

/* UART2 发送忙标志，发送完成中断中清零。 */
static volatile bit tx_busy = 0;

/**
 * @brief 初始化 UART2 和接收中断。
 *
 * Step 1: 配置 UART2 引脚、模式和 Timer2 波特率。
 * Step 2: 清空接收缓冲，并打开 UART2 中断。
 *
 * @return 无。
 */
void uart2_init(void)
{
	P1M1 |= 0x01;
	P1M0 &= (uint8_t)~0x01;
	P1M1 &= (uint8_t)~0x02;
	P1M0 |= 0x02;

	P_SW2 &= (uint8_t)~0x01;

	S2CON = 0x50;
	AUXR &= (uint8_t)~0x08;
	/* Timer2 产生 UART2 波特率。 */
	T2L = 0xCC;
	T2H = 0xFF;
	AUXR |= 0x14;

	S2CON &= (uint8_t)~(S2RI_FLAG | S2TI_FLAG);
	rx_head = 0;
	rx_tail = 0;
	tx_busy = 0;

	IE2 |= 0x01;
	EA = 1;
}

/**
 * @brief 通过 UART2 发送 1 字节。
 *
 * Step 1: 写入 S2BUF 启动发送。
 * Step 2: 等待发送完成标志或超时退出。
 *
 * @param dat 要发送的字节。
 * @return 无。
 */
void uart2_send_byte(uint8_t dat)
{
	uint16_t timeout = 10000;

	tx_busy = 1;
	S2BUF = dat;
	while (tx_busy && --timeout);
	tx_busy = 0;
}

/**
 * @brief 从 UART2 接收缓冲读取 1 字节。
 *
 * Step 1: 临时关中断，检查环形缓冲是否有数据。
 * Step 2: 有数据时取出并移动尾指针，最后恢复中断状态。
 *
 * @param dat 接收字节输出指针。
 * @return bit 1 表示读到数据，0 表示缓冲为空。
 */
bit uart2_get_byte(uint8_t *dat)
{
	bit has_data = 0;
	bit ea_save;

	ea_save = EA;
	EA = 0;

	/* 条件：接收缓冲中存在未读取字节。 */
	if (rx_head != rx_tail)
	{
		*dat = rx_buf[rx_tail];
		rx_tail = (uint8_t)((rx_tail + 1) & UART2_RX_BUF_MASK);
		has_data = 1;
	}
	EA = ea_save;

	return has_data;
}

/**
 * @brief UART2 中断服务函数。
 *
 * Step 1: 接收中断中读取 S2BUF，并写入环形缓冲。
 * Step 2: 发送完成中断中清除忙标志。
 *
 * @return 无。
 */
void uart2_isr(void) interrupt 8
{
	uint8_t dat;

	/* 条件：UART2 收到 1 字节数据。 */
	if (S2CON & S2RI_FLAG)
	{
		dat = S2BUF;
		S2CON &= (uint8_t)~S2RI_FLAG;
		rx_buf[rx_head] = dat;
		rx_head = (uint8_t)((rx_head + 1) & UART2_RX_BUF_MASK);

		/* 条件：写入后头尾相遇，说明接收缓冲已满。 */
		if (rx_head == rx_tail)
		{
			/* 接收缓冲满时丢弃最旧字节，保留最新命令。 */
			rx_tail = (uint8_t)((rx_tail + 1) & UART2_RX_BUF_MASK);
		}
	}

	/* 条件：UART2 当前字节发送完成。 */
	if (S2CON & S2TI_FLAG)
	{
		S2CON &= (uint8_t)~S2TI_FLAG;
		tx_busy = 0;
	}
}
