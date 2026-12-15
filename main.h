/******************************************************************************
 * Copyright (C) 2026 EternalChip, Inc.(Gmbh) or its affiliates.
 *
 * All Rights Reserved.
 *
 * @file main.h
 *
 * @par dependencies
 * - main.h
 *
 * @author CY
 * @brief 工程公共类型和系统参数定义。
 *
 * Processing flow:
 *
 * Step 1: 引入 STC8H 寄存器定义和基础库。
 * Step 2: 定义固定宽度类型和系统时钟参数。
 *
 * @version V1.0 2026-06-01
 *
 * @note 1 tab == 4 spaces!
 *
 *****************************************************************************/

#ifndef _MAIN_H_
#define _MAIN_H_

//******************************** Includes *********************************//
#include "STC8H.h"

#include <stdio.h>

//******************************** Includes *********************************//

//******************************** Defines **********************************//

typedef unsigned char   uint8_t;
typedef unsigned int   uint16_t;
typedef unsigned long  uint32_t;

//******************************** Defines **********************************//
/* 系统主频，单位 Hz。 */
#define SYS_CLK_HZ 24000000UL

//******************************** Declaring ********************************//

//******************************** Declaring ********************************//

#endif /* _MAIN_H_ */
