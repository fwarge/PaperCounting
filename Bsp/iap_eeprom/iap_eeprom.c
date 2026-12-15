/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file iap_eeprom.c
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief STC8H IAP 字节读写擦除驱动。
 *
 * Processing flow:
 *
 * Step 1: 配置 IAP 命令、地址和数据寄存器。
 * Step 2: 触发 IAP 时序，并在结束后关闭 IAP。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#include "iap_eeprom.h"
#include <intrins.h>

/* IAP 等待参数，按 24MHz 系统主频配置。 */
#define IAP_TPS_MHZ      24U

/* IAP 命令：读取 1 字节。 */
#define IAP_CMD_READ     1U

/* IAP 命令：编程写入 1 字节。 */
#define IAP_CMD_PROGRAM  2U

/* IAP 命令：擦除目标地址所在扇区。 */
#define IAP_CMD_ERASE    3U

/**
 * @brief 关闭 IAP 控制寄存器，恢复空闲状态。
 *
 * Step 1: 清除 IAP 使能、命令和触发寄存器。
 * Step 2: 将地址寄存器写到无效区，降低误操作风险。
 *
 * @return 无。
 */
static void iap_idle(void)
{
	/* 操作结束后关闭 IAP，防止后续代码误触发擦写。 */
	IAP_CONTR = 0;
	IAP_CMD = 0;
	IAP_TRIG = 0;
	IAP_ADDRH = 0x80;
	IAP_ADDRL = 0;
}

/**
 * @brief 执行一次 IAP 读、写或擦除命令。
 *
 * Step 1: 写入 IAP 命令、等待参数和目标地址。
 * Step 2: 发送触发序列，等待硬件完成后关闭 IAP。
 *
 * @param cmd IAP 命令字。
 * @param addr 片内 EEPROM 地址。
 * @return 无。
 */
static void iap_run(uint8_t cmd, uint16_t addr)
{
	IAP_CONTR = 0x80;
	IAP_TPS = IAP_TPS_MHZ;
	IAP_CMD = cmd;
	IAP_ADDRL = (uint8_t)addr;
	IAP_ADDRH = (uint8_t)(addr >> 8);
	/* 0x5A/0xA5 是 STC8H IAP 操作触发序列。 */
	IAP_TRIG = 0x5A;
	IAP_TRIG = 0xA5;
	_nop_();
	iap_idle();
}

/**
 * @brief 读取片内 EEPROM 指定地址的 1 字节。
 *
 * Step 1: 配置 IAP 读命令和目标地址。
 * Step 2: 触发 IAP 操作，并返回 IAP_DATA。
 *
 * @param addr 片内 EEPROM 地址。
 * @return uint8_t 读取到的字节数据。
 */
uint8_t iap_eeprom_read_byte(uint16_t addr)
{
	iap_run(IAP_CMD_READ, addr);
	return IAP_DATA;
}

/**
 * @brief 向片内 EEPROM 指定地址写入 1 字节。
 *
 * Step 1: 将待写数据放入 IAP_DATA。
 * Step 2: 配置 IAP 编程命令并触发写入。
 *
 * @param addr 片内 EEPROM 地址。
 * @param dat 要写入的字节数据。
 * @return 无。
 */
void iap_eeprom_program_byte(uint16_t addr, uint8_t dat)
{
	IAP_DATA = dat;
	iap_run(IAP_CMD_PROGRAM, addr);
}

/**
 * @brief 擦除片内 EEPROM 指定地址所在扇区。
 *
 * Step 1: 配置 IAP 擦除命令和目标地址。
 * Step 2: 触发 IAP 操作完成扇区擦除。
 *
 * @param addr 片内 EEPROM 扇区内任意地址。
 * @return 无。
 */
void iap_eeprom_erase_sector(uint16_t addr)
{
	iap_run(IAP_CMD_ERASE, addr);
}
