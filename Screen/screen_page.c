/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file screen_page.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief TJC 串口屏显示命令和文本格式化。
 *
 * Processing flow:
 *
 * Step 1: 拼接 TJC 文本控件赋值命令。
 * Step 2: 发送文本、频率和纸张数到串口屏。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "screen_page.h"
#include "uart2.h"

/* TJC t0 文本控件赋值命令前缀。 */
static uint8_t code prefix_t0[] = "t0.txt=\"";

/* TJC t1 文本控件赋值命令前缀，中文为“校准频率:”。 */
static uint8_t code prefix_t1[] = "t1.txt=\"\xD0\xA3\xD7\xBC\xC6\xB5\xC2\xCA:";

/* TJC t2 文本控件赋值命令前缀，中文为“测量频率:”。 */
static uint8_t code prefix_t2[] = "t2.txt=\"\xB2\xE2\xC1\xBF\xC6\xB5\xC2\xCA:";

/* TJC 文本赋值命令右引号。 */
static uint8_t code suffix_quote[] = "\"";

/* TJC 串口屏命令必须以 0xFF 0xFF 0xFF 作为帧尾。 */
static uint8_t code tail_ff[] = {0xFF, 0xFF, 0xFF};

/* GB2312 文本：“请先校准”。 */
static uint8_t code text_need_cal[] =
{
	0xC7, 0xEB, 0xCF, 0xC8, 0xD0, 0xA3, 0xD7, 0xBC,
	0x00
};

/* GB2312 文本：“正在测量”。 */
static uint8_t code text_measuring[] =
{
	0xD5, 0xFD, 0xD4, 0xDA, 0xB2, 0xE2, 0xC1, 0xBF,
	0x00
};

/* GB2312 文本：“当前纸张数:”。 */
static uint8_t code text_count_prefix[] =
{
	0xB5, 0xB1, 0xC7, 0xB0, 0xD6, 0xBD, 0xD5, 0xC5,
	0xCA, 0xFD, 0x3A, 0x00
};

/* GB2312 文本：“当前校准纸张数:”。 */
static uint8_t code text_cal_count_prefix[] =
{
	0xB5, 0xB1, 0xC7, 0xB0, 0xD0, 0xA3, 0xD7, 0xBC,
	0xD6, 0xBD, 0xD5, 0xC5, 0xCA, 0xFD, 0x3A, 0x00
};

/**
 * @brief 发送 code 区中以 0 结尾的字符串。
 *
 * Step 1: 从 code 指针逐字节读取。
 * Step 2: 遇到 0 结束，否则通过 UART2 发送。
 *
 * @param text code 区字符串指针。
 * @return 无。
 */
static void screen_send_code_string(uint8_t code *text)
{
	while (*text != 0)
	{
		uart2_send_byte(*text++);
	}
}

/**
 * @brief 发送 code 区中指定长度的字节数组。
 *
 * Step 1: 按 len 指定长度逐字节读取。
 * Step 2: 每个字节通过 UART2 发送。
 *
 * @param bytes code 区字节数组指针。
 * @param len 要发送的字节数。
 * @return 无。
 */
static void screen_send_code_bytes(uint8_t code *bytes, uint8_t len)
{
	while (len--)
	{
		uart2_send_byte(*bytes++);
	}
}

/**
 * @brief 向 t0 文本控件发送一段 code 文本。
 *
 * Step 1: 发送 t0.txt 命令前缀、文本和右引号。
 * Step 2: 发送 TJC 协议要求的三字节帧尾。
 *
 * @param text 要显示的 code 区文本。
 * @return 无。
 */
static void screen_send_t0_text_code(uint8_t code *text)
{
	screen_send_code_string(prefix_t0);
	screen_send_code_string(text);
	screen_send_code_string(suffix_quote);
	screen_send_code_bytes(tail_ff, 3);
}

/**
 * @brief 发送 32 位无符号数的十进制字符。
 *
 * Step 1: 低位取模转成临时字符。
 * Step 2: 反向输出临时缓冲，得到正确十进制顺序。
 *
 * @param value 要发送的数值。
 * @return 无。
 */
static void screen_send_u32_dec(uint32_t value)
{
	uint8_t buf[10];
	uint8_t len = 0;

	/* 条件：数值为 0 时直接发送字符 0。 */
	if (value == 0)
	{
		uart2_send_byte('0');
		return;
	}

	while (value > 0)
	{
		buf[len++] = (uint8_t)('0' + (value % 10UL));
		value /= 10UL;
	}

	while (len > 0)
	{
		uart2_send_byte(buf[--len]);
	}
}

/**
 * @brief 发送固定三位十进制字符。
 *
 * Step 1: 分别取百位、十位和个位。
 * Step 2: 将每一位转成 ASCII 字符发送。
 *
 * @param value 0 到 999 的数值。
 * @return 无。
 */
static void screen_send_u3_dec(uint16_t value)
{
	uart2_send_byte((uint8_t)('0' + (value / 100U)));
	uart2_send_byte((uint8_t)('0' + ((value / 10U) % 10U)));
	uart2_send_byte((uint8_t)('0' + (value % 10U)));
}

/**
 * @brief 初始化串口屏页面层。
 *
 * Step 1: 初始化 UART2 驱动。
 * Step 2: 准备后续串口屏显示命令发送。
 *
 * @return 无。
 */
void screen_page_init(void)
{
	uart2_init();
}

/**
 * @brief 显示请先校准提示。
 *
 * Step 1: 选择预置 GB2312 文本。
 * Step 2: 发送到 t0 文本控件。
 *
 * @return 无。
 */
void screen_page_show_need_calibration(void)
{
	screen_send_t0_text_code(text_need_cal);
}

/**
 * @brief 显示正在测量提示。
 *
 * Step 1: 选择预置 GB2312 文本。
 * Step 2: 发送到 t0 文本控件。
 *
 * @return 无。
 */
void screen_page_show_measuring(void)
{
	screen_send_t0_text_code(text_measuring);
}

/**
 * @brief 显示校准点测得的频率。
 *
 * Step 1: 将 Hz 拆成 kHz 整数和三位小数。
 * Step 2: 发送到 t1 文本控件。
 *
 * @param freq_hz 校准测得频率，单位 Hz。
 * @return 无。
 */
void screen_page_show_calibration_frequency(uint32_t freq_hz)
{
	uint32_t khz = freq_hz / 1000UL;

	screen_send_code_string(prefix_t1);

	/* 条件：kHz 整数部分小于 10，需要补前导 0。 */
	if (khz < 10UL)
	{
		uart2_send_byte('0');
	}
	screen_send_u32_dec(khz);
	uart2_send_byte('.');
	screen_send_u3_dec((uint16_t)(freq_hz % 1000UL));
	uart2_send_byte('K');
	uart2_send_byte('H');
	uart2_send_byte('z');
	screen_send_code_string(suffix_quote);
	screen_send_code_bytes(tail_ff, 3);
}

/**
 * @brief 显示普通测量得到的频率。
 *
 * Step 1: 将 Hz 拆成 kHz 整数和三位小数。
 * Step 2: 发送到 t2 文本控件。
 *
 * @param freq_hz 测量频率，单位 Hz。
 * @return 无。
 */
void screen_page_show_measurement_frequency(uint32_t freq_hz)
{
	uint32_t khz = freq_hz / 1000UL;

	screen_send_code_string(prefix_t2);

	/* 条件：kHz 整数部分小于 10，需要补前导 0。 */
	if (khz < 10UL)
	{
		uart2_send_byte('0');
	}
	screen_send_u32_dec(khz);
	uart2_send_byte('.');
	screen_send_u3_dec((uint16_t)(freq_hz % 1000UL));
	uart2_send_byte('K');
	uart2_send_byte('H');
	uart2_send_byte('z');
	screen_send_code_string(suffix_quote);
	screen_send_code_bytes(tail_ff, 3);
}

/**
 * @brief 显示当前测得的纸张数。
 *
 * Step 1: 发送当前纸张数前缀文本。
 * Step 2: 发送纸张数十进制字符并补齐帧尾。
 *
 * @param paper_count 当前纸张数。
 * @return 无。
 */
void screen_page_show_paper_count(uint8_t paper_count)
{
	screen_send_code_string(prefix_t0);
	screen_send_code_string(text_count_prefix);
	screen_send_u32_dec((uint32_t)paper_count);
	screen_send_code_string(suffix_quote);
	screen_send_code_bytes(tail_ff, 3);
}

/**
 * @brief 显示校准模式下选中的纸张数。
 *
 * Step 1: 发送校准纸张数前缀文本。
 * Step 2: 发送纸张数十进制字符并补齐帧尾。
 *
 * @param paper_count 当前校准纸张数。
 * @return 无。
 */
void screen_page_show_cal_paper_count(uint8_t paper_count)
{
	screen_send_code_string(prefix_t0);
	screen_send_code_string(text_cal_count_prefix);
	screen_send_u32_dec((uint32_t)paper_count);
	screen_send_code_string(suffix_quote);
	screen_send_code_bytes(tail_ff, 3);
}
