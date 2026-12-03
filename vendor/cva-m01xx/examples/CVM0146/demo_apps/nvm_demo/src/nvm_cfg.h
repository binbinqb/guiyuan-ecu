/* * Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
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

#ifndef _NVM_CFG_H_
#define _NVM_CFG_H_

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include "nvm_types.h"
#include "nvm_extra.h"
#include "nvm.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define NVM_BLOCK_NUM             (23)
#define NVM_QUEUE_NUM             (23)

#define NVM_BLOCK_TEST0_DATASET0      (0x10)
#define NVM_BLOCK_TEST1_DATASET0      (0x20)
#define NVM_BLOCK_TEST2_DATASET0      (0x30)
#define NVM_BLOCK_TEST3_DATASET0      (0x40)
#define NVM_BLOCK_TEST4_DATASET0      (0x50)
#define NVM_BLOCK_TEST5_DATASET0      (0x60)
#define NVM_BLOCK_TEST6_DATASET0      (0x70)
#define NVM_BLOCK_TEST7_DATASET0      (0x80)
#define NVM_BLOCK_TEST8_DATASET0      (0x90)
#define NVM_BLOCK_TEST8_DATASET1      (0x91)
#define NVM_BLOCK_TEST9_DATASET0      (0xa0)
#define NVM_BLOCK_TEST9_DATASET1      (0xa1)
#define NVM_BLOCK_TEST10_DATASET0      (0xb0)
#define NVM_BLOCK_TEST10_DATASET1      (0xb1)
#define NVM_BLOCK_TEST11_DATASET0      (0xc0)
#define NVM_BLOCK_TEST11_DATASET1      (0xc1)
#define NVM_BLOCK_TEST12_DATASET0      (0xd0)
#define NVM_BLOCK_TEST12_DATASET1      (0xd1)
#define NVM_BLOCK_TEST12_DATASET2      (0xd2)
#define NVM_BLOCK_TEST12_DATASET3      (0xd3)
#define NVM_BLOCK_TEST12_DATASET4      (0xd4)
#define NVM_BLOCK_TEST12_DATASET5      (0xd5)
#define NVM_BLOCK_TEST13_DATASET0      (0xe0)
#define NVM_BLOCK_TEST13_DATASET1      (0xe1)
#define NVM_BLOCK_TEST13_DATASET2      (0xe2)
#define NVM_BLOCK_TEST13_DATASET3      (0xe3)
#define NVM_BLOCK_TEST13_DATASET4      (0xe4)
#define NVM_BLOCK_TEST13_DATASET5      (0xe5)
#define NVM_BLOCK_TEST13_DATASET6      (0xe6)
#define NVM_BLOCK_TEST14_DATASET0      (0xf0)
#define NVM_BLOCK_TEST14_DATASET1      (0xf1)
#define NVM_BLOCK_TEST14_DATASET2      (0xf2)
#define NVM_BLOCK_TEST14_DATASET3      (0xf3)
#define NVM_BLOCK_TEST14_DATASET4      (0xf4)
#define NVM_BLOCK_TEST14_DATASET5      (0xf5)
#define NVM_BLOCK_TEST14_DATASET6      (0xf6)
#define NVM_BLOCK_TEST14_DATASET7      (0xf7)
#define NVM_BLOCK_TEST15_DATASET0      (0x100)
#define NVM_BLOCK_TEST15_DATASET1      (0x101)
#define NVM_BLOCK_TEST15_DATASET2      (0x102)
#define NVM_BLOCK_TEST15_DATASET3      (0x103)
#define NVM_BLOCK_TEST15_DATASET4      (0x104)
#define NVM_BLOCK_TEST15_DATASET5      (0x105)
#define NVM_BLOCK_TEST15_DATASET6      (0x106)
#define NVM_BLOCK_TEST15_DATASET7      (0x107)
#define NVM_BLOCK_TEST15_DATASET8      (0x108)
#define NVM_BLOCK_TEST16_DATASET0      (0x110)
#define NVM_BLOCK_TEST16_DATASET1      (0x111)
#define NVM_BLOCK_TEST16_DATASET2      (0x112)
#define NVM_BLOCK_TEST16_DATASET3      (0x113)
#define NVM_BLOCK_TEST16_DATASET4      (0x114)
#define NVM_BLOCK_TEST16_DATASET5      (0x115)
#define NVM_BLOCK_TEST16_DATASET6      (0x116)
#define NVM_BLOCK_TEST16_DATASET7      (0x117)
#define NVM_BLOCK_TEST16_DATASET8      (0x118)
#define NVM_BLOCK_TEST16_DATASET9      (0x119)
#define NVM_BLOCK_TEST17_DATASET0      (0x120)
#define NVM_BLOCK_TEST17_DATASET1      (0x121)
#define NVM_BLOCK_TEST17_DATASET2      (0x122)
#define NVM_BLOCK_TEST17_DATASET3      (0x123)
#define NVM_BLOCK_TEST17_DATASET4      (0x124)
#define NVM_BLOCK_TEST17_DATASET5      (0x125)
#define NVM_BLOCK_TEST17_DATASET6      (0x126)
#define NVM_BLOCK_TEST17_DATASET7      (0x127)
#define NVM_BLOCK_TEST17_DATASET8      (0x128)
#define NVM_BLOCK_TEST17_DATASET9      (0x129)
#define NVM_BLOCK_TEST17_DATASET10      (0x12a)
#define NVM_BLOCK_TEST18_DATASET0      (0x130)
#define NVM_BLOCK_TEST18_DATASET1      (0x131)
#define NVM_BLOCK_TEST18_DATASET2      (0x132)
#define NVM_BLOCK_TEST18_DATASET3      (0x133)
#define NVM_BLOCK_TEST18_DATASET4      (0x134)
#define NVM_BLOCK_TEST18_DATASET5      (0x135)
#define NVM_BLOCK_TEST18_DATASET6      (0x136)
#define NVM_BLOCK_TEST18_DATASET7      (0x137)
#define NVM_BLOCK_TEST18_DATASET8      (0x138)
#define NVM_BLOCK_TEST18_DATASET9      (0x139)
#define NVM_BLOCK_TEST18_DATASET10      (0x13a)
#define NVM_BLOCK_TEST18_DATASET11      (0x13b)
#define NVM_BLOCK_TEST19_DATASET0      (0x140)
#define NVM_BLOCK_TEST19_DATASET1      (0x141)
#define NVM_BLOCK_TEST19_DATASET2      (0x142)
#define NVM_BLOCK_TEST19_DATASET3      (0x143)
#define NVM_BLOCK_TEST19_DATASET4      (0x144)
#define NVM_BLOCK_TEST19_DATASET5      (0x145)
#define NVM_BLOCK_TEST19_DATASET6      (0x146)
#define NVM_BLOCK_TEST19_DATASET7      (0x147)
#define NVM_BLOCK_TEST19_DATASET8      (0x148)
#define NVM_BLOCK_TEST19_DATASET9      (0x149)
#define NVM_BLOCK_TEST19_DATASET10      (0x14a)
#define NVM_BLOCK_TEST19_DATASET11      (0x14b)
#define NVM_BLOCK_TEST19_DATASET12      (0x14c)
#define NVM_BLOCK_TEST20_DATASET0      (0x150)
#define NVM_BLOCK_TEST20_DATASET1      (0x151)
#define NVM_BLOCK_TEST20_DATASET2      (0x152)
#define NVM_BLOCK_TEST20_DATASET3      (0x153)
#define NVM_BLOCK_TEST20_DATASET4      (0x154)
#define NVM_BLOCK_TEST20_DATASET5      (0x155)
#define NVM_BLOCK_TEST20_DATASET6      (0x156)
#define NVM_BLOCK_TEST20_DATASET7      (0x157)
#define NVM_BLOCK_TEST20_DATASET8      (0x158)
#define NVM_BLOCK_TEST20_DATASET9      (0x159)
#define NVM_BLOCK_TEST20_DATASET10      (0x15a)
#define NVM_BLOCK_TEST20_DATASET11      (0x15b)
#define NVM_BLOCK_TEST20_DATASET12      (0x15c)
#define NVM_BLOCK_TEST20_DATASET13      (0x15d)
#define NVM_BLOCK_TEST21_DATASET0      (0x160)
#define NVM_BLOCK_TEST21_DATASET1      (0x161)
#define NVM_BLOCK_TEST21_DATASET2      (0x162)
#define NVM_BLOCK_TEST21_DATASET3      (0x163)
#define NVM_BLOCK_TEST21_DATASET4      (0x164)
#define NVM_BLOCK_TEST21_DATASET5      (0x165)
#define NVM_BLOCK_TEST21_DATASET6      (0x166)
#define NVM_BLOCK_TEST21_DATASET7      (0x167)
#define NVM_BLOCK_TEST21_DATASET8      (0x168)
#define NVM_BLOCK_TEST21_DATASET9      (0x169)
#define NVM_BLOCK_TEST21_DATASET10      (0x16a)
#define NVM_BLOCK_TEST21_DATASET11      (0x16b)
#define NVM_BLOCK_TEST21_DATASET12      (0x16c)
#define NVM_BLOCK_TEST21_DATASET13      (0x16d)
#define NVM_BLOCK_TEST21_DATASET14      (0x16e)
#define NVM_BLOCK_TEST22_DATASET0      (0x170)
/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
extern const NvmType nvm;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

#ifdef __cplusplus
}
#endif /* extern "C" */

#endif /* _FEE_CFG_H_ */

