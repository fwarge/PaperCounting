/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file paper_count.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief 纸张计数业务、校准表和 EEPROM 保存流程。
 *
 * Processing flow:
 *
 * Step 1: 加载或清空校准表，并进入测量模式。
 * Step 2: 根据屏幕命令执行校准、保存和测量显示。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "paper_count.h"
#include "iap_eeprom.h"
#include "measure_freq.h"
#include "screen_page.h"

/* 校准模式取值：当前处于校准录入流程。 */
#define CAL_MODE       1U

/* 校准模式取值：当前处于普通测量流程。 */
#define MEASURE_MODE   0U

/* 校准表状态：本次校准流程中已有新录入。 */
#define CAL_DIRTY      1U

/* 校准表状态：本次校准流程中没有新录入。 */
#define CAL_NOT_DIRTY  0U

/* 校准表最多保存的纸张数和频率配对数量。 */
#define CAL_PAIRS       40U

/* 校准表保存在片内 EEPROM 的起始地址。 */
#define CAL_EE_ADDR     0x0000

/* EEPROM 校准数据格式魔数第 1 字节。 */
#define CAL_EE_MAGIC_0  0xA5

/* EEPROM 校准数据格式魔数第 2 字节。 */
#define CAL_EE_MAGIC_1  0x5A

/* EEPROM 中校准表原始数据字节数。 */
#define CAL_EE_BYTES    (CAL_PAIRS * 2U * 4U)

/*
 * 校准表存储格式：
 * 偶数下标保存纸张数，奇数下标保存对应频率 Hz。
 */
static uint32_t xdata g_cal[CAL_PAIRS * 2U];

/* 校准模式 */
static bit gf_cal_mode = MEASURE_MODE;

/* 校准表脏 */
static bit gf_cal_dirty = CAL_NOT_DIRTY;

/**
 * @brief 查询指定纸张数对应的校准频率。
 *
 * Step 1: 过滤无效纸张数，并遍历校准表。
 * Step 2: 找到匹配纸张数时返回频率，否则返回 0。
 *
 * @param count 纸张数。
 * @return uint32_t 对应频率，0 表示未录入。
 */
static uint32_t calibration_freq_of_count(uint8_t count)
{
	uint8_t k;

	/* 条件：纸张数无效时，直接返回未录入。 */
	if (count == 0)
	{
		return 0;
	}

	for (k = 0; k < CAL_PAIRS; k++)
	{
		/* 条件：当前槽位纸张数与查询纸张数匹配。 */
		if (g_cal[2U * k] == (uint32_t)count)
		{
			return g_cal[2U * k + 1U];
		}
	}

	return 0;
}

/**
 * @brief 清空 RAM 中的校准表。
 *
 * Step 1: 遍历校准表全部存储单元。
 * Step 2: 将纸张数和频率字段全部置 0。
 *
 * @return 无。
 */
static void calibration_reset(void)
{
	uint8_t i;

	for (i = 0; i < CAL_PAIRS * 2U; i++)
	{
		g_cal[i] = 0;
	}
}

/**
 * @brief 录入或更新一个纸张数的校准频率。
 *
 * Step 1: 如果纸张数已存在，则直接更新频率。
 * Step 2: 否则写入第一个空闲校准槽位。
 *
 * @param count 纸张数。
 * @param freq_hz 该纸张数对应的测量频率。
 * @return 无。
 */
static void calibration_store_point(uint8_t count, uint32_t freq_hz)
{
	uint8_t k;

	/* 条件：纸张数无效时，不录入校准点。 */
	if (count == 0)
	{
		return;
	}

	for (k = 0; k < CAL_PAIRS; k++)
	{
		/* 条件：当前纸张数已录入，直接更新频率。 */
		if (g_cal[2U * k] == (uint32_t)count)
		{
			g_cal[2U * k + 1U] = freq_hz;
			return;
		}
	}

	for (k = 0; k < CAL_PAIRS; k++)
	{
		/* 条件：当前槽位为空，写入新的校准点。 */
		if (g_cal[2U * k] == 0)
		{
			g_cal[2U * k] = (uint32_t)count;
			g_cal[2U * k + 1U] = freq_hz;
			return;
		}
	}
}

/**
 * @brief 判断校准表是否具备测量条件。
 *
 * Step 1: 统计已录入的有效校准点数量。
 * Step 2: 至少录入 2 个点时认为可以插值测量。
 *
 * @return bit 1 表示校准可用，0 表示校准点不足。
 */
static bit calibration_is_ready(void)
{
	uint8_t k;
	uint8_t cnt = 0;

	for (k = 0; k < CAL_PAIRS; k++)
	{
		/* 条件：当前槽位已经录入纸张数。 */
		if (g_cal[2U * k] != 0)
		{
			/* 条件：有效校准点数量已满足插值要求。 */
			if (++cnt >= 2)
			{
				return 1;
			}
		}
	}

	return 0;
}

/**
 * @brief 将当前校准表保存到片内 EEPROM。
 *
 * Step 1: 擦除保存扇区，并写入魔数和校准表原始字节。
 * Step 2: 追加 8 位累加校验和，再恢复中断状态。
 *
 * @return 无。
 */
static void calibration_save(void)
{
	uint16_t i;
	uint8_t b;
	uint8_t sum;
	uint8_t xdata *p;
	uint16_t addr;
	bit ea_save;

	ea_save = EA;

	/* 保存 EEPROM 时关中断，避免 IAP 时序被打断。 */
	EA = 0;

	/* 原格式保持不变：扇区头两个字节写入魔数。 */
	iap_eeprom_erase_sector(CAL_EE_ADDR);
	iap_eeprom_program_byte(CAL_EE_ADDR + 0, CAL_EE_MAGIC_0);
	iap_eeprom_program_byte(CAL_EE_ADDR + 1, CAL_EE_MAGIC_1);

	/* 校准表按字节写入，最后追加 8 位累加校验和。 */
	p = (uint8_t xdata *)g_cal;
	sum = 0;
	addr = CAL_EE_ADDR + 2;
	for (i = 0; i < CAL_EE_BYTES; i++)
	{
		b = p[i];
		sum += b;
		iap_eeprom_program_byte(addr++, b);
	}
	iap_eeprom_program_byte(addr, sum);

	EA = ea_save;
}

/**
 * @brief 从片内 EEPROM 加载校准表。
 *
 * Step 1: 检查保存区魔数，确认数据格式有效。
 * Step 2: 读取校准表字节，并校验 8 位累加和。
 *
 * @return bit 1 表示加载成功，0 表示数据无效。
 */
static bit calibration_load(void)
{
	uint16_t i;
	uint8_t b;
	uint8_t sum;
	uint8_t xdata *p;
	uint16_t addr;

	/* 条件：魔数第 1 字节不匹配，保存区无效。 */
	if (iap_eeprom_read_byte(CAL_EE_ADDR + 0) != CAL_EE_MAGIC_0)
	{
		return 0;
	}

	/* 条件：魔数第 2 字节不匹配，保存区无效。 */
	if (iap_eeprom_read_byte(CAL_EE_ADDR + 1) != CAL_EE_MAGIC_1)
	{
		return 0;
	}

	p = (uint8_t xdata *)g_cal;
	sum = 0;
	addr = CAL_EE_ADDR + 2;
	for (i = 0; i < CAL_EE_BYTES; i++)
	{
		b = iap_eeprom_read_byte(addr++);
		sum += b;
		p[i] = b;
	}

	/* 校验和不匹配时清表，避免使用损坏的校准数据。 */
	/* 条件：保存区校验和与实际累加结果不一致。 */
	if (iap_eeprom_read_byte(addr) != sum)
	{
		calibration_reset();
		return 0;
	}

	return 1;
}

/**
 * @brief 根据校准表把频率换算成放大 100 倍的纸张数。
 *
 * Step 1: 找出校准表中最小和最大纸张数。
 * Step 2: 按频率变化方向在线性区间内插值。
 *
 * @param freq_hz 当前测量频率。
 * @return uint16_t 纸张数乘以 100 后的结果。
 */
static uint16_t calibration_paper_x100(uint32_t freq_hz)
{
	uint8_t k;
	uint8_t c;
	uint8_t n_min;
	uint8_t n_max;
	uint8_t n2;
	uint8_t prev;
	uint32_t fa;
	uint32_t fb;
	uint32_t d;
	uint32_t frac;
	bit ascending;

	/* 扫描校准表，找出已录入纸张数的有效范围。 */
	n_min = 0;
	n_max = 0;
	for (k = 0; k < CAL_PAIRS; k++)
	{
		c = (uint8_t)g_cal[2U * k];

		/* 条件：当前槽位已经录入纸张数。 */
		if (c != 0)
		{
			/* 条件：当前纸张数是已知最小值。 */
			if (n_min == 0 || c < n_min)
			{
				n_min = c;
			}

			/* 条件：当前纸张数大于已知最大值。 */
			if (c > n_max)
			{
				n_max = c;
			}
		}
	}

	/* 有效校准点不足时，不能计算插值结果。 */
	/* 条件：没有有效范围，或只有 1 个有效纸张数。 */
	if (n_min == 0 || n_min == n_max)
	{
		return 0;
	}

	/* 判断频率随纸张数增加是递增还是递减。 */
	ascending =
		(calibration_freq_of_count(n_max) >=
		 calibration_freq_of_count(n_min)) ? 1 : 0;

	/* 条件：校准频率随纸张数增加而递增。 */
	if (ascending)
	{
		/* 递增曲线：低于最小校准点时，用前两个点向左外推。 */
		/* 条件：当前频率低于或等于最小纸张数校准频率。 */
		if (freq_hz <= calibration_freq_of_count(n_min))
		{
			for (n2 = n_min + 1U; n2 <= n_max; n2++)
			{
				/* 条件：找到下一个已录入校准点。 */
				if (calibration_freq_of_count(n2) != 0)
				{
					break;
				}
			}
			fa = calibration_freq_of_count(n_min);
			fb = calibration_freq_of_count(n2);

			/* 条件：相邻点频率异常，回退到最小纸张数。 */
			if (fb <= fa)
			{
				return (uint16_t)n_min * 100U;
			}

			d = fb - fa;
			frac = ((fa - freq_hz) *
					(uint32_t)(n2 - n_min) *
					100UL + d / 2UL) / d;

			/* 条件：外推结果小于等于 0 张。 */
			if (frac >= (uint32_t)n_min * 100UL)
			{
				return 0;
			}

			return (uint16_t)((uint32_t)n_min * 100UL - frac);
		}

		/* 递增曲线：高于最大校准点时，直接钳位到最大纸张数。 */
		/* 条件：当前频率高于或等于最大纸张数校准频率。 */
		if (freq_hz >= calibration_freq_of_count(n_max))
		{
			return (uint16_t)n_max * 100U;
		}
		/* 递增曲线：在两个有效校准点之间做线性插值。 */
		prev = n_min;
		for (c = n_min + 1U; c <= n_max; c++)
		{
			/* 未录入的纸张数没有频率点，跳过该槽位。 */
			/* 条件：当前纸张数未录入校准频率。 */
			if (calibration_freq_of_count(c) == 0)
			{
				continue;
			}

			/* 条件：当前频率落在 prev 与 c 两点之间。 */
			if (freq_hz <= calibration_freq_of_count(c))
			{
				fa = calibration_freq_of_count(prev);
				fb = calibration_freq_of_count(c);

				/* 条件：区间频率异常，回退到前一个点。 */
				if (fb <= fa)
				{
					return (uint16_t)prev * 100U;
				}

				d = fb - fa;
				frac = ((freq_hz - fa) *
						(uint32_t)(c - prev) *
						100UL + d / 2UL) / d;
				return (uint16_t)((uint32_t)prev * 100UL + frac);
			}
			prev = c;
		}
		return (uint16_t)n_max * 100U;
	}

	/* 递减曲线：高于最小校准点时，用前两个点向左外推。 */
	/* 条件：当前频率高于或等于最小纸张数校准频率。 */
	if (freq_hz >= calibration_freq_of_count(n_min))
	{
		for (n2 = n_min + 1U; n2 <= n_max; n2++)
		{
			/* 条件：找到下一个已录入校准点。 */
			if (calibration_freq_of_count(n2) != 0)
			{
				break;
			}
		}
		fa = calibration_freq_of_count(n_min);
		fb = calibration_freq_of_count(n2);

		/* 条件：相邻点频率异常，回退到最小纸张数。 */
		if (fa <= fb)
		{
			return (uint16_t)n_min * 100U;
		}

		d = fa - fb;
		frac = ((freq_hz - fa) *
				(uint32_t)(n2 - n_min) *
				100UL + d / 2UL) / d;

		/* 条件：外推结果小于等于 0 张。 */
		if (frac >= (uint32_t)n_min * 100UL)
		{
			return 0;
		}

		return (uint16_t)((uint32_t)n_min * 100UL - frac);
	}

	/* 递减曲线：低于最大校准点时，直接钳位到最大纸张数。 */
	/* 条件：当前频率低于或等于最大纸张数校准频率。 */
	if (freq_hz <= calibration_freq_of_count(n_max))
	{
		return (uint16_t)n_max * 100U;
	}

	/* 递减曲线：在两个有效校准点之间做线性插值。 */
	prev = n_min;
	for (c = n_min + 1U; c <= n_max; c++)
	{
		/* 未录入的纸张数没有频率点，跳过该槽位。 */
		/* 条件：当前纸张数未录入校准频率。 */
		if (calibration_freq_of_count(c) == 0)
		{
			continue;
		}

		/* 条件：当前频率落在 prev 与 c 两点之间。 */
		if (freq_hz >= calibration_freq_of_count(c))
		{
			fa = calibration_freq_of_count(prev);
			fb = calibration_freq_of_count(c);

			/* 条件：区间频率异常，回退到前一个点。 */
			if (fa <= fb)
			{
				return (uint16_t)prev * 100U;
			}

			d = fa - fb;
			frac = ((fa - freq_hz) *
					(uint32_t)(c - prev) *
					100UL + d / 2UL) / d;
			return (uint16_t)((uint32_t)prev * 100UL + frac);
		}
		prev = c;
	}
	return (uint16_t)n_max * 100U;
}

/**
 * @brief 根据频率换算最接近的整数纸张数。
 *
 * Step 1: 调用插值函数得到放大 100 倍的纸张数。
 * Step 2: 加 50 后除以 100，实现四舍五入。
 *
 * @param freq_hz 当前测量频率。
 * @return uint8_t 整数纸张数。
 */
static uint8_t calibration_frequency_to_paper(uint32_t freq_hz)
{
	return (uint8_t)((calibration_paper_x100(freq_hz) + 50U) / 100U);
}

/**
 * @brief 执行一次测量并刷新屏幕显示。
 *
 * Step 1: 校准表可用时测频，并换算纸张数。
 * Step 2: 显示测量频率和纸张数，否则提示先校准。
 *
 * @return 无。
 */
static void paper_count_do_measure(void)
{
	uint32_t freq_hz;
	uint8_t paper;

	/* 条件：校准表已经满足测量所需的最少校准点。 */
	if (calibration_is_ready())
	{
		screen_page_show_measuring();
		freq_hz = measure_freq_measure_filtered_hz();
		paper = calibration_frequency_to_paper(freq_hz);
		screen_page_show_measurement_frequency(freq_hz);
		screen_page_show_paper_count(paper);
	}
	else
	{
		screen_page_show_need_calibration();
	}
}

/**
 * @brief 初始化纸张计数业务。
 *
 * Step 1: 初始化测频驱动，并尝试从 EEPROM 加载校准表。
 * Step 2: 加载失败时清空校准表，并恢复测量模式。
 *
 * @return 无。
 */
void paper_count_init(void)
{
	measure_freq_init();

	/* 条件：EEPROM 中没有可用校准表。 */
	if (0 == calibration_load())
	{
		calibration_reset();
	}
	gf_cal_mode = MEASURE_MODE;
	gf_cal_dirty = CAL_NOT_DIRTY;
}

/**
 * @brief 处理串口屏解析后的业务命令。
 *
 * Step 1: 根据命令切换校准模式、录入校准点或触发测量。
 * Step 2: 必要时保存校准表，并调用页面层更新显示。
 *
 * @param cmd 串口屏解析后的逻辑命令指针。
 * @return 无。
 */
void paper_count_handle_command(screen_cmd_t *cmd)
{
	uint32_t freq_hz;

	/* 条件：命令指针无效，直接忽略本次处理。 */
	if (cmd == NULL)
	{
		return;
	}

	/* 条件：收到进入校准模式命令。 */
	if (cmd->type == SCREEN_CMD_ENTER_CAL)
	{
		/* 进入校准模式时清脏标志，等待新的校准点录入。 */
		gf_cal_mode = CAL_MODE;
		gf_cal_dirty = CAL_NOT_DIRTY;
	}

	/* 条件：收到普通测量命令。 */
	else if (cmd->type == SCREEN_CMD_MEASURE)
	{
		/* 条件：当前仍处于校准模式。 */
		if (CAL_MODE == gf_cal_mode)
		{
			/* 校准模式下测量前，先按条件保存 EEPROM。 */
			/* 条件：校准表已修改，并且有效点数量满足保存要求。 */
			if ((CAL_DIRTY == gf_cal_dirty) && calibration_is_ready())
			{
				calibration_save();
			}
			/* 保存后退出校准模式，后续执行普通测量流程。 */
			gf_cal_mode = MEASURE_MODE;
			gf_cal_dirty = CAL_NOT_DIRTY;
		}
		paper_count_do_measure();
	}

	/* 条件：校准模式下收到显示纸张数命令。 */
	else if ((cmd->type == SCREEN_CMD_SHOW_CAL_COUNT) &&
			 (CAL_MODE == gf_cal_mode))
	{
		/* 显示命令只更新当前校准纸张数，不修改校准表。 */
		screen_page_show_cal_paper_count(cmd->paper_count);
	}

	/* 条件：校准模式下收到录入校准点命令。 */
	else if ((cmd->type == SCREEN_CMD_RECORD_CAL_POINT) &&
			 (CAL_MODE == gf_cal_mode))
	{
		/* 录入命令先测频、存表、显示频率，再标记校准表已修改。 */
		freq_hz = measure_freq_measure_filtered_hz();
		calibration_store_point(cmd->paper_count, freq_hz);
		screen_page_show_calibration_frequency(freq_hz);
		gf_cal_dirty = CAL_DIRTY;
	}
}
