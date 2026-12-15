/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file measure_freq.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief T0/T1 闸门测频驱动。
 *
 * Processing flow:
 *
 * Step 1: 用 T0 统计外部 555 脉冲数量。
 * Step 2: 用 T1 轮询形成闸门时间，并换算频率。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "measure_freq.h"

/* 单次测频的闸门时间，单位 ms。 */
#define GATE_MS     500U

/* 滤波测频的采样次数。 */
#define SAMPLE_CNT  5U

/* 多次测频采样结果缓存，单位 Hz。 */
static uint32_t g_meas_freq[SAMPLE_CNT];

/* T0 溢出扩展高 16 位计数，由中断更新。 */
static volatile uint16_t g_t0_high = 0;

/**
 * @brief Timer0 溢出中断，扩展外部计数高位。
 *
 * Step 1: T0 低 16 位计数溢出后进入中断。
 * Step 2: 高 16 位软件计数加 1。
 *
 * @return 无。
 */
void measure_freq_t0_isr(void) interrupt 1
{
	g_t0_high++;
}

/**
 * @brief 重装 Timer1 的 1ms 初值。
 *
 * Step 1: 写入 TH1 高字节初值。
 * Step 2: 写入 TL1 低字节初值。
 *
 * @return 无。
 */
static void timer1_reload_1ms(void)
{
	TH1 = 0xA2;
	TL1 = 0x40;
}

/**
 * @brief 阻塞等待 Timer1 产生 1ms 定时标志。
 *
 * Step 1: 重装 Timer1，并启动计数。
 * Step 2: 轮询 TF1，置位后停止 Timer1。
 *
 * @return 无。
 */
static void timer1_wait_1ms(void)
{
	TF1 = 0;
	timer1_reload_1ms();
	TR1 = 1;
	/* T1 轮询 TF1 形成 1ms 闸门节拍。 */
	while (TF1 == 0);
	TR1 = 0;
	TF1 = 0;
}

/**
 * @brief 执行一次固定闸门时间的频率测量。
 *
 * Step 1: 清零 T0 和软件高位计数后打开闸门。
 * Step 2: 等待 GATE_MS 后读取计数，并换算为 Hz。
 *
 * @return uint32_t 单次测得频率，单位 Hz。
 */
static uint32_t measure_freq_once_hz(void)
{
	uint16_t i;
	uint32_t count;
	bit ea_save;

	TR0 = 0;
	TF0 = 0;
	TH0 = 0;
	TL0 = 0;
	g_t0_high = 0;

	TR0 = 1;
	for (i = 0; i < GATE_MS; i++)
	{
		timer1_wait_1ms();
	}
	TR0 = 0;

	ea_save = EA;
	/* 读 T0 32 位计数时临时关中断，避免高位被改写。 */
	EA = 0;

	/* 条件：停止闸门后发现 T0 仍有未处理溢出。 */
	if (TF0)
	{
		g_t0_high++;
		TF0 = 0;
	}
	count = ((uint32_t)g_t0_high << 16) | ((uint16_t)TH0 << 8) | TL0;
	EA = ea_save;

	return count * 1000UL / GATE_MS;
}

/**
 * @brief 对采样频率做升序插入排序。
 *
 * Step 1: 从第二个采样点开始向前比较。
 * Step 2: 将较大元素后移，并插入当前采样值。
 *
 * @return 无。
 */
static void sort_samples(void)
{
	uint8_t i;
	uint8_t j;
	uint32_t tmp;

	for (i = 1; i < SAMPLE_CNT; i++)
	{
		tmp = g_meas_freq[i];
		j = i;
		while (j > 0 && g_meas_freq[j - 1] > tmp)
		{
			g_meas_freq[j] = g_meas_freq[j - 1];
			j--;
		}
		g_meas_freq[j] = tmp;
	}
}

/**
 * @brief 初始化 T0/T1 闸门测频驱动。
 *
 * Step 1: 配置 P3.4 为 T0 外部计数输入。
 * Step 2: 配置 T0/T1 工作模式，并打开 T0 溢出中断。
 *
 * @return 无。
 */
void measure_freq_init(void)
{
	/* T0 外部计数输入接 P3.4，配置为高阻输入。 */
	P3M1 |= 0x10;
	P3M0 &= (uint8_t)~0x10;

	TMOD = 0x15;
	AUXR |= 0x40;

	TR0 = 0;
	TR1 = 0;
	TF0 = 0;
	TF1 = 0;

	g_t0_high = 0;
	ET0 = 1;
}

/**
 * @brief 使用 Timer1 产生毫秒级阻塞延时。
 *
 * Step 1: 每次等待 Timer1 产生 1ms 标志。
 * Step 2: 重复 ms 次形成指定延时。
 *
 * @param ms 延时毫秒数。
 * @return 无。
 */
void measure_freq_delay_ms(uint16_t ms)
{
	while (ms--)
	{
		timer1_wait_1ms();
	}
}

/**
 * @brief 多次测频后滤波得到频率值。
 *
 * Step 1: 连续采集多个单次闸门频率。
 * Step 2: 排序后取中间三点平均。
 *
 * @return uint32_t 滤波后的频率，单位 Hz。
 */
uint32_t measure_freq_measure_filtered_hz(void)
{
	uint8_t i;
	uint8_t mid;
	uint32_t sum;

	for (i = 0; i < SAMPLE_CNT; i++)
	{
		g_meas_freq[i] = measure_freq_once_hz();
	}

	sort_samples();
	mid = SAMPLE_CNT / 2U;
	sum = g_meas_freq[mid - 1U] + g_meas_freq[mid] + g_meas_freq[mid + 1U];
	return sum / 3UL;
}
