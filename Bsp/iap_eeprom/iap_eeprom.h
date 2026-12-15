/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file iap_eeprom.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief STC8H IAP 字节读写擦除驱动。
 *
 * Processing flow:
 *
 * Step 1: 对外提供片内 EEPROM 字节读写接口。
 * Step 2: 对外提供片内 EEPROM 扇区擦除接口。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/
#ifndef __IAP_EEPROM_H__
#define __IAP_EEPROM_H__

#include "main.h"

/**
 * @brief 读取片内 EEPROM 指定地址的 1 字节。
 *
 * Step 1: 配置 IAP 读命令和目标地址。
 * Step 2: 触发 IAP 操作，并返回 IAP_DATA。
 *
 * @param addr 片内 EEPROM 地址。
 * @return uint8_t 读取到的字节数据。
 */
uint8_t iap_eeprom_read_byte(uint16_t addr);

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
void iap_eeprom_program_byte(uint16_t addr, uint8_t dat);

/**
 * @brief 擦除片内 EEPROM 指定地址所在扇区。
 *
 * Step 1: 配置 IAP 擦除命令和目标地址。
 * Step 2: 触发 IAP 操作完成扇区擦除。
 *
 * @param addr 片内 EEPROM 扇区内任意地址。
 * @return 无。
 */
void iap_eeprom_erase_sector(uint16_t addr);

#endif
