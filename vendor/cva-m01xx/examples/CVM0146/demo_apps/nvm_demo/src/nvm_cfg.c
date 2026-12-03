/*
 * Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
 * All rights reserved.
 *
 * Shenzhen CVA Innovation CO.,LTD (CVA chip) is supplying this file for use
 * exclusively with CVA's microcontroller products. This file can be freely
 * distributed within development tools that are supporting such microcontroller
 * products.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 * OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 * CVA SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 * OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "nvm_cfg.h"
#include "fee_cfg.h"
#include "nvm_types.h"
#include "fee_internal.h"
#include "nvm_internal.h"
#include "nvm_statemachine.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define NVM_BLOCK_TEST0      (0x10)
#define NVM_BLOCK_TEST1      (0x20)
#define NVM_BLOCK_TEST2      (0x30)
#define NVM_BLOCK_TEST3      (0x40)
#define NVM_BLOCK_TEST4      (0x50)
#define NVM_BLOCK_TEST5      (0x60)
#define NVM_BLOCK_TEST6      (0x70)
#define NVM_BLOCK_TEST7      (0x80)
#define NVM_BLOCK_TEST8      (0x90)
#define NVM_BLOCK_TEST9      (0xa0)
#define NVM_BLOCK_TEST10      (0xb0)
#define NVM_BLOCK_TEST11      (0xc0)
#define NVM_BLOCK_TEST12      (0xd0)
#define NVM_BLOCK_TEST13      (0xe0)
#define NVM_BLOCK_TEST14      (0xf0)
#define NVM_BLOCK_TEST15      (0x100)
#define NVM_BLOCK_TEST16      (0x110)
#define NVM_BLOCK_TEST17      (0x120)
#define NVM_BLOCK_TEST18      (0x130)
#define NVM_BLOCK_TEST19      (0x140)
#define NVM_BLOCK_TEST20      (0x150)
#define NVM_BLOCK_TEST21      (0x160)
#define NVM_BLOCK_TEST22      (0x170)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
const uint8_t nvmBlockTest0DataSet0RomBuff[1] = {0x11};
const uint8_t nvmBlockTest1DataSet0RomBuff[2] = {0x22,0x22};
const uint8_t nvmBlockTest2DataSet0RomBuff[3] = {0x33,0x33,0x33};
const uint8_t nvmBlockTest3DataSet0RomBuff[4] = {0x44,0x44,0x44,0x44};
const uint8_t nvmBlockTest4DataSet0RomBuff[5] = {0x55,0x55,0x55,0x55,0x55};
const uint8_t nvmBlockTest5DataSet0RomBuff[6] = {0x66,0x66,0x66,0x66,0x66,0x66};
const uint8_t nvmBlockTest6DataSet0RomBuff[7] = {0x77,0x77,0x77,0x77,0x77,0x77,0x77};
const uint8_t nvmBlockTest7DataSet0RomBuff[8] = {0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88};
const uint8_t nvmBlockTest8DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest8DataSet1RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest9DataSet0RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest9DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest10DataSet0RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest10DataSet1RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest11DataSet0RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest11DataSet1RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest12DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest12DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest12DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest12DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest12DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest12DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest13DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest13DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest13DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest13DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest13DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest13DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest13DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest14DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest14DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest14DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest14DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest14DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest14DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest14DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest14DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest15DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest15DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest15DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest15DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest15DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest15DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest15DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest15DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest15DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest16DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest16DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest16DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest16DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest16DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest16DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest16DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest16DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest16DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest16DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest17DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest17DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest17DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest17DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest17DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest17DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest17DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest17DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest17DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest17DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest17DataSet10RomBuff[8] = {0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A};
const uint8_t nvmBlockTest18DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest18DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest18DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest18DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest18DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest18DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest18DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest18DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest18DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest18DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest18DataSet10RomBuff[8] = {0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A};
const uint8_t nvmBlockTest18DataSet11RomBuff[8] = {0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B};
const uint8_t nvmBlockTest19DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest19DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest19DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest19DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest19DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest19DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest19DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest19DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest19DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest19DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest19DataSet10RomBuff[8] = {0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A};
const uint8_t nvmBlockTest19DataSet11RomBuff[8] = {0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B};
const uint8_t nvmBlockTest19DataSet12RomBuff[8] = {0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C};
const uint8_t nvmBlockTest20DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest20DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest20DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest20DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest20DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest20DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest20DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest20DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest20DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest20DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest20DataSet10RomBuff[8] = {0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A};
const uint8_t nvmBlockTest20DataSet11RomBuff[8] = {0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B};
const uint8_t nvmBlockTest20DataSet12RomBuff[8] = {0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C};
const uint8_t nvmBlockTest20DataSet13RomBuff[8] = {0x9D,0x9D,0x9D,0x9D,0x9D,0x9D,0x9D,0x9D};
const uint8_t nvmBlockTest21DataSet0RomBuff[8] = {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};
const uint8_t nvmBlockTest21DataSet1RomBuff[8] = {0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91};
const uint8_t nvmBlockTest21DataSet2RomBuff[8] = {0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92};
const uint8_t nvmBlockTest21DataSet3RomBuff[8] = {0x93,0x93,0x93,0x93,0x93,0x93,0x93,0x93};
const uint8_t nvmBlockTest21DataSet4RomBuff[8] = {0x94,0x94,0x94,0x94,0x94,0x94,0x94,0x94};
const uint8_t nvmBlockTest21DataSet5RomBuff[8] = {0x95,0x95,0x95,0x95,0x95,0x95,0x95,0x95};
const uint8_t nvmBlockTest21DataSet6RomBuff[8] = {0x96,0x96,0x96,0x96,0x96,0x96,0x96,0x96};
const uint8_t nvmBlockTest21DataSet7RomBuff[8] = {0x97,0x97,0x97,0x97,0x97,0x97,0x97,0x97};
const uint8_t nvmBlockTest21DataSet8RomBuff[8] = {0x98,0x98,0x98,0x98,0x98,0x98,0x98,0x98};
const uint8_t nvmBlockTest21DataSet9RomBuff[8] = {0x99,0x99,0x99,0x99,0x99,0x99,0x99,0x99};
const uint8_t nvmBlockTest21DataSet10RomBuff[8] = {0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A,0x9A};
const uint8_t nvmBlockTest21DataSet11RomBuff[8] = {0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B,0x9B};
const uint8_t nvmBlockTest21DataSet12RomBuff[8] = {0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C,0x9C};
const uint8_t nvmBlockTest21DataSet13RomBuff[8] = {0x9D,0x9D,0x9D,0x9D,0x9D,0x9D,0x9D,0x9D};
const uint8_t nvmBlockTest21DataSet14RomBuff[8] = {0x9E,0x9E,0x9E,0x9E,0x9E,0x9E,0x9E,0x9E};
const uint8_t nvmBlockTest22DataSet0RomBuff[8] = {0x9E,0x9E,0x9E,0x9E,0x9E,0x9E,0x9E,0x9E};

uint8_t nvmBlockTest0DataSet0RamBuff[8];
uint8_t nvmBlockTest1DataSet0RamBuff[8];
uint8_t nvmBlockTest2DataSet0RamBuff[8];
uint8_t nvmBlockTest3DataSet0RamBuff[8];
uint8_t nvmBlockTest4DataSet0RamBuff[8];
uint8_t nvmBlockTest5DataSet0RamBuff[8];
uint8_t nvmBlockTest6DataSet0RamBuff[8];
uint8_t nvmBlockTest7DataSet0RamBuff[8];
uint8_t nvmBlockTest8DataSet0RamBuff[16];
uint8_t nvmBlockTest8DataSet1RamBuff[16];
uint8_t nvmBlockTest9DataSet0RamBuff[16];
uint8_t nvmBlockTest9DataSet1RamBuff[16];
uint8_t nvmBlockTest10DataSet0RamBuff[16];
uint8_t nvmBlockTest10DataSet1RamBuff[16];
uint8_t nvmBlockTest11DataSet0RamBuff[16];
uint8_t nvmBlockTest11DataSet1RamBuff[16];
uint8_t nvmBlockTest12DataSet0RamBuff[16];
uint8_t nvmBlockTest12DataSet1RamBuff[16];
uint8_t nvmBlockTest12DataSet2RamBuff[16];
uint8_t nvmBlockTest12DataSet3RamBuff[16];
uint8_t nvmBlockTest12DataSet4RamBuff[16];
uint8_t nvmBlockTest12DataSet5RamBuff[16];
uint8_t nvmBlockTest13DataSet0RamBuff[16];
uint8_t nvmBlockTest13DataSet1RamBuff[16];
uint8_t nvmBlockTest13DataSet2RamBuff[16];
uint8_t nvmBlockTest13DataSet3RamBuff[16];
uint8_t nvmBlockTest13DataSet4RamBuff[16];
uint8_t nvmBlockTest13DataSet5RamBuff[16];
uint8_t nvmBlockTest13DataSet6RamBuff[16];
uint8_t nvmBlockTest14DataSet0RamBuff[16];
uint8_t nvmBlockTest14DataSet1RamBuff[16];
uint8_t nvmBlockTest14DataSet2RamBuff[16];
uint8_t nvmBlockTest14DataSet3RamBuff[16];
uint8_t nvmBlockTest14DataSet4RamBuff[16];
uint8_t nvmBlockTest14DataSet5RamBuff[16];
uint8_t nvmBlockTest14DataSet6RamBuff[16];
uint8_t nvmBlockTest14DataSet7RamBuff[16];
uint8_t nvmBlockTest15DataSet0RamBuff[16];
uint8_t nvmBlockTest15DataSet1RamBuff[16];
uint8_t nvmBlockTest15DataSet2RamBuff[16];
uint8_t nvmBlockTest15DataSet3RamBuff[16];
uint8_t nvmBlockTest15DataSet4RamBuff[16];
uint8_t nvmBlockTest15DataSet5RamBuff[16];
uint8_t nvmBlockTest15DataSet6RamBuff[16];
uint8_t nvmBlockTest15DataSet7RamBuff[16];
uint8_t nvmBlockTest15DataSet8RamBuff[16];
uint8_t nvmBlockTest16DataSet0RamBuff[16];
uint8_t nvmBlockTest16DataSet1RamBuff[16];
uint8_t nvmBlockTest16DataSet2RamBuff[16];
uint8_t nvmBlockTest16DataSet3RamBuff[16];
uint8_t nvmBlockTest16DataSet4RamBuff[16];
uint8_t nvmBlockTest16DataSet5RamBuff[16];
uint8_t nvmBlockTest16DataSet6RamBuff[16];
uint8_t nvmBlockTest16DataSet7RamBuff[16];
uint8_t nvmBlockTest16DataSet8RamBuff[16];
uint8_t nvmBlockTest16DataSet9RamBuff[16];
uint8_t nvmBlockTest17DataSet0RamBuff[16];
uint8_t nvmBlockTest17DataSet1RamBuff[16];
uint8_t nvmBlockTest17DataSet2RamBuff[16];
uint8_t nvmBlockTest17DataSet3RamBuff[16];
uint8_t nvmBlockTest17DataSet4RamBuff[16];
uint8_t nvmBlockTest17DataSet5RamBuff[16];
uint8_t nvmBlockTest17DataSet6RamBuff[16];
uint8_t nvmBlockTest17DataSet7RamBuff[16];
uint8_t nvmBlockTest17DataSet8RamBuff[16];
uint8_t nvmBlockTest17DataSet9RamBuff[16];
uint8_t nvmBlockTest17DataSet10RamBuff[16];
uint8_t nvmBlockTest18DataSet0RamBuff[16];
uint8_t nvmBlockTest18DataSet1RamBuff[16];
uint8_t nvmBlockTest18DataSet2RamBuff[16];
uint8_t nvmBlockTest18DataSet3RamBuff[16];
uint8_t nvmBlockTest18DataSet4RamBuff[16];
uint8_t nvmBlockTest18DataSet5RamBuff[16];
uint8_t nvmBlockTest18DataSet6RamBuff[16];
uint8_t nvmBlockTest18DataSet7RamBuff[16];
uint8_t nvmBlockTest18DataSet8RamBuff[16];
uint8_t nvmBlockTest18DataSet9RamBuff[16];
uint8_t nvmBlockTest18DataSet10RamBuff[16];
uint8_t nvmBlockTest18DataSet11RamBuff[16];
uint8_t nvmBlockTest19DataSet0RamBuff[16];
uint8_t nvmBlockTest19DataSet1RamBuff[16];
uint8_t nvmBlockTest19DataSet2RamBuff[16];
uint8_t nvmBlockTest19DataSet3RamBuff[16];
uint8_t nvmBlockTest19DataSet4RamBuff[16];
uint8_t nvmBlockTest19DataSet5RamBuff[16];
uint8_t nvmBlockTest19DataSet6RamBuff[16];
uint8_t nvmBlockTest19DataSet7RamBuff[16];
uint8_t nvmBlockTest19DataSet8RamBuff[16];
uint8_t nvmBlockTest19DataSet9RamBuff[16];
uint8_t nvmBlockTest19DataSet10RamBuff[16];
uint8_t nvmBlockTest19DataSet11RamBuff[16];
uint8_t nvmBlockTest19DataSet12RamBuff[16];
uint8_t nvmBlockTest20DataSet0RamBuff[16];
uint8_t nvmBlockTest20DataSet1RamBuff[16];
uint8_t nvmBlockTest20DataSet2RamBuff[16];
uint8_t nvmBlockTest20DataSet3RamBuff[16];
uint8_t nvmBlockTest20DataSet4RamBuff[16];
uint8_t nvmBlockTest20DataSet5RamBuff[16];
uint8_t nvmBlockTest20DataSet6RamBuff[16];
uint8_t nvmBlockTest20DataSet7RamBuff[16];
uint8_t nvmBlockTest20DataSet8RamBuff[16];
uint8_t nvmBlockTest20DataSet9RamBuff[16];
uint8_t nvmBlockTest20DataSet10RamBuff[16];
uint8_t nvmBlockTest20DataSet11RamBuff[16];
uint8_t nvmBlockTest20DataSet12RamBuff[16];
uint8_t nvmBlockTest20DataSet13RamBuff[16];
uint8_t nvmBlockTest21DataSet0RamBuff[16];
uint8_t nvmBlockTest21DataSet1RamBuff[16];
uint8_t nvmBlockTest21DataSet2RamBuff[16];
uint8_t nvmBlockTest21DataSet3RamBuff[16];
uint8_t nvmBlockTest21DataSet4RamBuff[16];
uint8_t nvmBlockTest21DataSet5RamBuff[16];
uint8_t nvmBlockTest21DataSet6RamBuff[16];
uint8_t nvmBlockTest21DataSet7RamBuff[16];
uint8_t nvmBlockTest21DataSet8RamBuff[16];
uint8_t nvmBlockTest21DataSet9RamBuff[16];
uint8_t nvmBlockTest21DataSet10RamBuff[16];
uint8_t nvmBlockTest21DataSet11RamBuff[16];
uint8_t nvmBlockTest21DataSet12RamBuff[16];
uint8_t nvmBlockTest21DataSet13RamBuff[16];
uint8_t nvmBlockTest21DataSet14RamBuff[16];
uint8_t nvmBlockTest22DataSet0RamBuff[8];

const Nvm_BlockBuffType nvmBlockTest0Buff[1] =
{
    {nvmBlockTest0DataSet0RomBuff, nvmBlockTest0DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest1Buff[1] =
{
    {nvmBlockTest1DataSet0RomBuff, nvmBlockTest1DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest2Buff[1] =
{
    {nvmBlockTest2DataSet0RomBuff, nvmBlockTest2DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest3Buff[1] =
{
    {nvmBlockTest3DataSet0RomBuff, nvmBlockTest3DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest4Buff[1] =
{
    {nvmBlockTest4DataSet0RomBuff, nvmBlockTest4DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest5Buff[1] =
{
    {nvmBlockTest5DataSet0RomBuff, nvmBlockTest5DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest6Buff[1] =
{
    {nvmBlockTest6DataSet0RomBuff, nvmBlockTest6DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest7Buff[1] =
{
    {nvmBlockTest7DataSet0RomBuff, nvmBlockTest7DataSet0RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest8Buff[2] =
{
    {nvmBlockTest8DataSet0RomBuff, nvmBlockTest8DataSet0RamBuff},
    {nvmBlockTest8DataSet1RomBuff, nvmBlockTest8DataSet1RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest9Buff[2] =
{
    {nvmBlockTest9DataSet0RomBuff, nvmBlockTest9DataSet0RamBuff},
    {nvmBlockTest9DataSet1RomBuff, nvmBlockTest9DataSet1RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest10Buff[2] =
{
    {nvmBlockTest10DataSet0RomBuff, nvmBlockTest10DataSet0RamBuff},
    {nvmBlockTest10DataSet1RomBuff, nvmBlockTest10DataSet1RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest11Buff[2] =
{
    {nvmBlockTest11DataSet0RomBuff, nvmBlockTest11DataSet0RamBuff},
    {nvmBlockTest11DataSet1RomBuff, nvmBlockTest11DataSet1RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest12Buff[6] =
{
    {nvmBlockTest12DataSet0RomBuff, nvmBlockTest12DataSet0RamBuff},
    {nvmBlockTest12DataSet1RomBuff, nvmBlockTest12DataSet1RamBuff},
    {nvmBlockTest12DataSet2RomBuff, nvmBlockTest12DataSet2RamBuff},
    {nvmBlockTest12DataSet3RomBuff, nvmBlockTest12DataSet3RamBuff},
    {nvmBlockTest12DataSet4RomBuff, nvmBlockTest12DataSet4RamBuff},
    {nvmBlockTest12DataSet5RomBuff, nvmBlockTest12DataSet5RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest13Buff[7] =
{
    {nvmBlockTest13DataSet0RomBuff, nvmBlockTest13DataSet0RamBuff},
    {nvmBlockTest13DataSet1RomBuff, nvmBlockTest13DataSet1RamBuff},
    {nvmBlockTest13DataSet2RomBuff, nvmBlockTest13DataSet2RamBuff},
    {nvmBlockTest13DataSet3RomBuff, nvmBlockTest13DataSet3RamBuff},
    {nvmBlockTest13DataSet4RomBuff, nvmBlockTest13DataSet4RamBuff},
    {nvmBlockTest13DataSet5RomBuff, nvmBlockTest13DataSet5RamBuff},
    {nvmBlockTest13DataSet6RomBuff, nvmBlockTest13DataSet6RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest14Buff[8] =
{
    {nvmBlockTest14DataSet0RomBuff, nvmBlockTest14DataSet0RamBuff},
    {nvmBlockTest14DataSet1RomBuff, nvmBlockTest14DataSet1RamBuff},
    {nvmBlockTest14DataSet2RomBuff, nvmBlockTest14DataSet2RamBuff},
    {nvmBlockTest14DataSet3RomBuff, nvmBlockTest14DataSet3RamBuff},
    {nvmBlockTest14DataSet4RomBuff, nvmBlockTest14DataSet4RamBuff},
    {nvmBlockTest14DataSet5RomBuff, nvmBlockTest14DataSet5RamBuff},
    {nvmBlockTest14DataSet6RomBuff, nvmBlockTest14DataSet6RamBuff},
    {nvmBlockTest14DataSet7RomBuff, nvmBlockTest14DataSet7RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest15Buff[9] =
{
    {nvmBlockTest15DataSet0RomBuff, nvmBlockTest15DataSet0RamBuff},
    {nvmBlockTest15DataSet1RomBuff, nvmBlockTest15DataSet1RamBuff},
    {nvmBlockTest15DataSet2RomBuff, nvmBlockTest15DataSet2RamBuff},
    {nvmBlockTest15DataSet3RomBuff, nvmBlockTest15DataSet3RamBuff},
    {nvmBlockTest15DataSet4RomBuff, nvmBlockTest15DataSet4RamBuff},
    {nvmBlockTest15DataSet5RomBuff, nvmBlockTest15DataSet5RamBuff},
    {nvmBlockTest15DataSet6RomBuff, nvmBlockTest15DataSet6RamBuff},
    {nvmBlockTest15DataSet7RomBuff, nvmBlockTest15DataSet7RamBuff},
    {nvmBlockTest15DataSet8RomBuff, nvmBlockTest15DataSet8RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest16Buff[10] =
{
    {nvmBlockTest16DataSet0RomBuff, nvmBlockTest16DataSet0RamBuff},
    {nvmBlockTest16DataSet1RomBuff, nvmBlockTest16DataSet1RamBuff},
    {nvmBlockTest16DataSet2RomBuff, nvmBlockTest16DataSet2RamBuff},
    {nvmBlockTest16DataSet3RomBuff, nvmBlockTest16DataSet3RamBuff},
    {nvmBlockTest16DataSet4RomBuff, nvmBlockTest16DataSet4RamBuff},
    {nvmBlockTest16DataSet5RomBuff, nvmBlockTest16DataSet5RamBuff},
    {nvmBlockTest16DataSet6RomBuff, nvmBlockTest16DataSet6RamBuff},
    {nvmBlockTest16DataSet7RomBuff, nvmBlockTest16DataSet7RamBuff},
    {nvmBlockTest16DataSet8RomBuff, nvmBlockTest16DataSet8RamBuff},
    {nvmBlockTest16DataSet9RomBuff, nvmBlockTest16DataSet9RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest17Buff[11] =
{
    {nvmBlockTest17DataSet0RomBuff, nvmBlockTest17DataSet0RamBuff},
    {nvmBlockTest17DataSet1RomBuff, nvmBlockTest17DataSet1RamBuff},
    {nvmBlockTest17DataSet2RomBuff, nvmBlockTest17DataSet2RamBuff},
    {nvmBlockTest17DataSet3RomBuff, nvmBlockTest17DataSet3RamBuff},
    {nvmBlockTest17DataSet4RomBuff, nvmBlockTest17DataSet4RamBuff},
    {nvmBlockTest17DataSet5RomBuff, nvmBlockTest17DataSet5RamBuff},
    {nvmBlockTest17DataSet6RomBuff, nvmBlockTest17DataSet6RamBuff},
    {nvmBlockTest17DataSet7RomBuff, nvmBlockTest17DataSet7RamBuff},
    {nvmBlockTest17DataSet8RomBuff, nvmBlockTest17DataSet8RamBuff},
    {nvmBlockTest17DataSet9RomBuff, nvmBlockTest17DataSet9RamBuff},
    {nvmBlockTest17DataSet10RomBuff, nvmBlockTest17DataSet10RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest18Buff[12] =
{
    {nvmBlockTest18DataSet0RomBuff, nvmBlockTest18DataSet0RamBuff},
    {nvmBlockTest18DataSet1RomBuff, nvmBlockTest18DataSet1RamBuff},
    {nvmBlockTest18DataSet2RomBuff, nvmBlockTest18DataSet2RamBuff},
    {nvmBlockTest18DataSet3RomBuff, nvmBlockTest18DataSet3RamBuff},
    {nvmBlockTest18DataSet4RomBuff, nvmBlockTest18DataSet4RamBuff},
    {nvmBlockTest18DataSet5RomBuff, nvmBlockTest18DataSet5RamBuff},
    {nvmBlockTest18DataSet6RomBuff, nvmBlockTest18DataSet6RamBuff},
    {nvmBlockTest18DataSet7RomBuff, nvmBlockTest18DataSet7RamBuff},
    {nvmBlockTest18DataSet8RomBuff, nvmBlockTest18DataSet8RamBuff},
    {nvmBlockTest18DataSet9RomBuff, nvmBlockTest18DataSet9RamBuff},
    {nvmBlockTest18DataSet10RomBuff, nvmBlockTest18DataSet10RamBuff},
    {nvmBlockTest18DataSet11RomBuff, nvmBlockTest18DataSet11RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest19Buff[13] =
{
    {nvmBlockTest19DataSet0RomBuff, nvmBlockTest19DataSet0RamBuff},
    {nvmBlockTest19DataSet1RomBuff, nvmBlockTest19DataSet1RamBuff},
    {nvmBlockTest19DataSet2RomBuff, nvmBlockTest19DataSet2RamBuff},
    {nvmBlockTest19DataSet3RomBuff, nvmBlockTest19DataSet3RamBuff},
    {nvmBlockTest19DataSet4RomBuff, nvmBlockTest19DataSet4RamBuff},
    {nvmBlockTest19DataSet5RomBuff, nvmBlockTest19DataSet5RamBuff},
    {nvmBlockTest19DataSet6RomBuff, nvmBlockTest19DataSet6RamBuff},
    {nvmBlockTest19DataSet7RomBuff, nvmBlockTest19DataSet7RamBuff},
    {nvmBlockTest19DataSet8RomBuff, nvmBlockTest19DataSet8RamBuff},
    {nvmBlockTest19DataSet9RomBuff, nvmBlockTest19DataSet9RamBuff},
    {nvmBlockTest19DataSet10RomBuff, nvmBlockTest19DataSet10RamBuff},
    {nvmBlockTest19DataSet11RomBuff, nvmBlockTest19DataSet11RamBuff},
    {nvmBlockTest19DataSet12RomBuff, nvmBlockTest19DataSet12RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest20Buff[14] =
{
    {nvmBlockTest20DataSet0RomBuff, nvmBlockTest20DataSet0RamBuff},
    {nvmBlockTest20DataSet1RomBuff, nvmBlockTest20DataSet1RamBuff},
    {nvmBlockTest20DataSet2RomBuff, nvmBlockTest20DataSet2RamBuff},
    {nvmBlockTest20DataSet3RomBuff, nvmBlockTest20DataSet3RamBuff},
    {nvmBlockTest20DataSet4RomBuff, nvmBlockTest20DataSet4RamBuff},
    {nvmBlockTest20DataSet5RomBuff, nvmBlockTest20DataSet5RamBuff},
    {nvmBlockTest20DataSet6RomBuff, nvmBlockTest20DataSet6RamBuff},
    {nvmBlockTest20DataSet7RomBuff, nvmBlockTest20DataSet7RamBuff},
    {nvmBlockTest20DataSet8RomBuff, nvmBlockTest20DataSet8RamBuff},
    {nvmBlockTest20DataSet9RomBuff, nvmBlockTest20DataSet9RamBuff},
    {nvmBlockTest20DataSet10RomBuff, nvmBlockTest20DataSet10RamBuff},
    {nvmBlockTest20DataSet11RomBuff, nvmBlockTest20DataSet11RamBuff},
    {nvmBlockTest20DataSet12RomBuff, nvmBlockTest20DataSet12RamBuff},
    {nvmBlockTest20DataSet13RomBuff, nvmBlockTest20DataSet13RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest21Buff[15] =
{
    {nvmBlockTest21DataSet0RomBuff, nvmBlockTest21DataSet0RamBuff},
    {nvmBlockTest21DataSet1RomBuff, nvmBlockTest21DataSet1RamBuff},
    {nvmBlockTest21DataSet2RomBuff, nvmBlockTest21DataSet2RamBuff},
    {nvmBlockTest21DataSet3RomBuff, nvmBlockTest21DataSet3RamBuff},
    {nvmBlockTest21DataSet4RomBuff, nvmBlockTest21DataSet4RamBuff},
    {nvmBlockTest21DataSet5RomBuff, nvmBlockTest21DataSet5RamBuff},
    {nvmBlockTest21DataSet6RomBuff, nvmBlockTest21DataSet6RamBuff},
    {nvmBlockTest21DataSet7RomBuff, nvmBlockTest21DataSet7RamBuff},
    {nvmBlockTest21DataSet8RomBuff, nvmBlockTest21DataSet8RamBuff},
    {nvmBlockTest21DataSet9RomBuff, nvmBlockTest21DataSet9RamBuff},
    {nvmBlockTest21DataSet10RomBuff, nvmBlockTest21DataSet10RamBuff},
    {nvmBlockTest21DataSet11RomBuff, nvmBlockTest21DataSet11RamBuff},
    {nvmBlockTest21DataSet12RomBuff, nvmBlockTest21DataSet12RamBuff},
    {nvmBlockTest21DataSet13RomBuff, nvmBlockTest21DataSet13RamBuff},
    {nvmBlockTest21DataSet14RomBuff, nvmBlockTest21DataSet14RamBuff}
};

const Nvm_BlockBuffType nvmBlockTest22Buff[1] =
{
    {nvmBlockTest22DataSet0RomBuff, nvmBlockTest22DataSet0RamBuff}
};

Nvm_BlockInfoType nvmBlockTest0Info[1];
Nvm_BlockInfoType nvmBlockTest1Info[1];
Nvm_BlockInfoType nvmBlockTest2Info[1];
Nvm_BlockInfoType nvmBlockTest3Info[1];
Nvm_BlockInfoType nvmBlockTest4Info[1];
Nvm_BlockInfoType nvmBlockTest5Info[1];
Nvm_BlockInfoType nvmBlockTest6Info[1];
Nvm_BlockInfoType nvmBlockTest7Info[1];
Nvm_BlockInfoType nvmBlockTest8Info[2];
Nvm_BlockInfoType nvmBlockTest9Info[2];
Nvm_BlockInfoType nvmBlockTest10Info[2];
Nvm_BlockInfoType nvmBlockTest11Info[2];
Nvm_BlockInfoType nvmBlockTest12Info[6];
Nvm_BlockInfoType nvmBlockTest13Info[7];
Nvm_BlockInfoType nvmBlockTest14Info[8];
Nvm_BlockInfoType nvmBlockTest15Info[9];
Nvm_BlockInfoType nvmBlockTest16Info[10];
Nvm_BlockInfoType nvmBlockTest17Info[11];
Nvm_BlockInfoType nvmBlockTest18Info[12];
Nvm_BlockInfoType nvmBlockTest19Info[13];
Nvm_BlockInfoType nvmBlockTest20Info[14];
Nvm_BlockInfoType nvmBlockTest21Info[15];
Nvm_BlockInfoType nvmBlockTest22Info[1];


uint8_t nvmBlockTest0TempRamBuff[8];
uint8_t nvmBlockTest1TempRamBuff[8];
uint8_t nvmBlockTest2TempRamBuff[8];
uint8_t nvmBlockTest3TempRamBuff[8];
uint8_t nvmBlockTest4TempRamBuff[8];
uint8_t nvmBlockTest5TempRamBuff[8];
uint8_t nvmBlockTest6TempRamBuff[16];
uint8_t nvmBlockTest7TempRamBuff[16];
uint8_t nvmBlockTest8TempRamBuff[16];
uint8_t nvmBlockTest9TempRamBuff[16];
uint8_t nvmBlockTest10TempRamBuff[16];
uint8_t nvmBlockTest11TempRamBuff[16];
uint8_t nvmBlockTest12TempRamBuff[16];
uint8_t nvmBlockTest13TempRamBuff[16];
uint8_t nvmBlockTest14TempRamBuff[16];
uint8_t nvmBlockTest15TempRamBuff[16];
uint8_t nvmBlockTest16TempRamBuff[16];
uint8_t nvmBlockTest17TempRamBuff[16];
uint8_t nvmBlockTest18TempRamBuff[16];
uint8_t nvmBlockTest19TempRamBuff[16];
uint8_t nvmBlockTest20TempRamBuff[16];
uint8_t nvmBlockTest21TempRamBuff[16];
uint8_t nvmBlockTest22TempRamBuff[16];

const Nvm_BlockItemType blockItems[NVM_BLOCK_NUM] =
{
    {
        NVM_BLOCK_TEST0,
        1,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC8,
        1,
        nvmBlockTest0Buff,
        nvmBlockTest0Info,
        nvmBlockTest0TempRamBuff
    },
    {
        NVM_BLOCK_TEST1,
        2,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC_NONE,
        2,
        nvmBlockTest1Buff,
        nvmBlockTest1Info,
        nvmBlockTest1TempRamBuff
    },
    {
        NVM_BLOCK_TEST2,
        3,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC8,
        3,
        nvmBlockTest2Buff,
        nvmBlockTest2Info,
        nvmBlockTest2TempRamBuff
    },
    {
        NVM_BLOCK_TEST3,
        4,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC_NONE,
        4,
        nvmBlockTest3Buff,
        nvmBlockTest3Info,
        nvmBlockTest3TempRamBuff
    },
    {
        NVM_BLOCK_TEST4,
        5,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC8,
        5,
        nvmBlockTest4Buff,
        nvmBlockTest4Info,
        nvmBlockTest4TempRamBuff
    },
    {
        NVM_BLOCK_TEST5,
        6,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC_NONE,
        6,
        nvmBlockTest5Buff,
        nvmBlockTest5Info,
        nvmBlockTest5TempRamBuff
    },
    {
        NVM_BLOCK_TEST6,
        7,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC8,
        7,
        nvmBlockTest6Buff,
        nvmBlockTest6Info,
        nvmBlockTest6TempRamBuff
    },
    {
        NVM_BLOCK_TEST7,
        8,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC_NONE,
        8,
        nvmBlockTest7Buff,
        nvmBlockTest7Info,
        nvmBlockTest7TempRamBuff
    },
    {
        NVM_BLOCK_TEST8,
        8,
        NVM_BLOCK_REDUNDANT,
        2,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest8Buff,
        nvmBlockTest8Info,
        nvmBlockTest8TempRamBuff
    },
    {
        NVM_BLOCK_TEST9,
        8,
        NVM_BLOCK_REDUNDANT,
        2,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest9Buff,
        nvmBlockTest9Info,
        nvmBlockTest9TempRamBuff
    },
    {
        NVM_BLOCK_TEST10,
        8,
        NVM_BLOCK_REDUNDANT,
        2,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest10Buff,
        nvmBlockTest10Info,
        nvmBlockTest10TempRamBuff
    },
    {
        NVM_BLOCK_TEST11,
        8,
        NVM_BLOCK_REDUNDANT,
        2,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest11Buff,
        nvmBlockTest11Info,
        nvmBlockTest11TempRamBuff
    },
    {
        NVM_BLOCK_TEST12,
        8,
        NVM_BLOCK_DATASET,
        6,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest12Buff,
        nvmBlockTest12Info,
        nvmBlockTest12TempRamBuff
    },
    {
        NVM_BLOCK_TEST13,
        8,
        NVM_BLOCK_DATASET,
        7,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest13Buff,
        nvmBlockTest13Info,
        nvmBlockTest13TempRamBuff
    },
    {
        NVM_BLOCK_TEST14,
        8,
        NVM_BLOCK_DATASET,
        8,
        true,
        NVM_CRC8,
        9,
        nvmBlockTest14Buff,
        nvmBlockTest14Info,
        nvmBlockTest14TempRamBuff
    },
    {
        NVM_BLOCK_TEST15,
        8,
        NVM_BLOCK_DATASET,
        9,
        true,
        NVM_CRC8,
        2,
        nvmBlockTest15Buff,
        nvmBlockTest15Info,
        nvmBlockTest15TempRamBuff
    },
    {
        NVM_BLOCK_TEST16,
        8,
        NVM_BLOCK_DATASET,
        10,
        true,
        NVM_CRC8,
        2,
        nvmBlockTest16Buff,
        nvmBlockTest16Info,
        nvmBlockTest16TempRamBuff
    },
    {
        NVM_BLOCK_TEST17,
        8,
        NVM_BLOCK_DATASET,
        11,
        true,
        NVM_CRC8,
        2,
        nvmBlockTest17Buff,
        nvmBlockTest17Info,
        nvmBlockTest17TempRamBuff
    },
    {
        NVM_BLOCK_TEST18,
        8,
        NVM_BLOCK_DATASET,
        12,
        true,
        NVM_CRC8,
        3,
        nvmBlockTest18Buff,
        nvmBlockTest18Info,
        nvmBlockTest18TempRamBuff
    },
    {
        NVM_BLOCK_TEST19,
        8,
        NVM_BLOCK_DATASET,
        13,
        true,
        NVM_CRC8,
        3,
        nvmBlockTest19Buff,
        nvmBlockTest19Info,
        nvmBlockTest19TempRamBuff
    },
    {
        NVM_BLOCK_TEST20,
        8,
        NVM_BLOCK_DATASET,
        14,
        true,
        NVM_CRC8,
        4,
        nvmBlockTest20Buff,
        nvmBlockTest20Info,
        nvmBlockTest20TempRamBuff
    },
    {
        NVM_BLOCK_TEST21,
        8,
        NVM_BLOCK_DATASET,
        15,
        true,
        NVM_CRC8,
        4,
        nvmBlockTest21Buff,
        nvmBlockTest21Info,
        nvmBlockTest21TempRamBuff
    },
    {
        NVM_BLOCK_TEST22,
        8,
        NVM_BLOCK_NORMAL,
        1,
        true,
        NVM_CRC_NONE,
        6,
        nvmBlockTest22Buff,
        nvmBlockTest22Info,
        nvmBlockTest22TempRamBuff
    },
};const Nvm_BlockType blockTable[1] =
{
    NVM_BLOCK_NUM,
    blockItems
};
const Nvm_StateMachineType stateMachine[] =
{
    {NULL,                              NULL},
    {NULL,                              Nvm_StateMachine_Idle},
    {Nvm_StateMachine_Read_Entry,       Nvm_StateMachine_Read},
    {Nvm_StateMachine_Write_Entry,      Nvm_StateMachine_Write},
    {Nvm_StateMachine_ReadAll_Entry,    Nvm_StateMachine_ReadAll},
    {Nvm_StateMachine_WriteAll_Entry,   Nvm_StateMachine_WriteAll},
    {Nvm_StateMachine_Erase_Entry,      Nvm_StateMachine_Erase},
    {Nvm_StateMachine_EraseAll_Entry,   Nvm_StateMachine_EraseAll},
    {NULL,                              NULL},
};

const Nvm_MethodType method = 
{
        Nvm_WriteMethod,
        Nvm_ReadMethod,
        Fee_InternalCalcCrc8,
        Nvm_GetJobResult,
        Nvm_GetFeeStatus
};

Nvm_QueueMemberType members[NVM_QUEUE_NUM];

Nvm_QueueType queue =
{
    0,
    NVM_QUEUE_NUM,
    members
};

Nvm_EraseJobType            eraseJob;
Nvm_ReadJobType             readJob;
Nvm_WriteJobType            writeJob;
Nvm_ReadAllJobType          readAllJob;
Nvm_WriteAllJobType         writeAllJob;
Nvm_EraseAllJobType         eraseAllJob;
Nvm_ImmediateReadJobType    immediateReadJob;
Nvm_ImmediateWriteJobType   immediateWriteJob;


Nvm_RunTimeType runtime =
{
    NVM_STATE_UNINIT,
    NVM_STATE_UNINIT,
    &queue,
    &eraseJob,
    &readJob,
    &writeJob,
    &readAllJob,
    &writeAllJob,
    &eraseAllJob,
    &immediateReadJob,
    &immediateWriteJob
};

const NvmType nvm =
{
    blockTable,
    stateMachine,
    &method,
    &runtime
};
/*******************************************************************************
 * the functions
 ******************************************************************************/




