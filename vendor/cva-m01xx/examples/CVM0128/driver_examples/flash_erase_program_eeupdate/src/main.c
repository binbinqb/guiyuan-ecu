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

/*! \brief Flash erase\program\eee_update example
 *         erase:      erase_sector and read1s_sector to check
 *         program:    program_sector and program_phrase
 *         eee_update: note: eee_en depends on chip settings
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief Mem data Init
 */
void InitMemWithCharValue(uint8_t *addr, uint32_t len, uint8_t initval)
{
    uint8_t *buf = addr;
    int      n   = 0;

    for(n = 0; n < len; n++)
    {
        buf[n] = (unsigned char)(n + initval);
    }
}

/*! \brief data Compare
 */
bool DataCompare(const uint8_t *data0, uint8_t *data1, uint32_t len)
{
    uint32_t cnt = 0U;
    for(cnt = 0U; cnt < len; cnt++)
    {
        if(data0[cnt] != data1[cnt])
        {
            return false;
        }
    }
    return true;
}

int main(void)
{
    /* Write your local variable definition here */
    static FlashDrv_ConfigType flashConfig;
    uint32_t                  *testFlsAddr0   = (uint32_t *)(0x1E000);
    uint32_t                  *testFlsAddr1   = (uint32_t *)(0x1E800);
    uint8_t                    srcData0[1024] = {0};
    uint8_t                    srcData1[8]    = {0};
    FlashDrv_Status            ret            = FLASHDRV_STATUS_SUCCESS;
    bool                       cmpRet         = true;
    bool                       eeeEn         = false;
    bool                       eeeRamRdy     = false;
    uint8_t                    eeeRamProtSt  = 0xFF;

    /* Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    ret = FlashDrv_EraseSector(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SCTERS_RETRY);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* erase fail */
        ;
    }
    ret = FlashDrv_Read1sSection(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SECTOR_SIZE);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* read1s fail */
        ;
    }
    InitMemWithCharValue(srcData0, 1024, 0x55);
    FlashDrv_ProgramSection(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SECTOR_SIZE, srcData0);
    cmpRet = DataCompare((uint8_t *)srcData0, (uint8_t *)testFlsAddr0, FLASHDRV_SECTOR_SIZE);
    if(cmpRet == false)
    {
        /* program sector fail */
        ;
    }

    ret = FlashDrv_EraseSector(&mcu.flashDrv, testFlsAddr1, FLASHDRV_SCTERS_RETRY);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* erase fail */
        ;
    }

    ret = FlashDrv_Read1sSection(&mcu.flashDrv, testFlsAddr1, FLASHDRV_PHRASE_SIZE);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* target phrase is not erased */
        ;
    }

    srcData1[0] = 0x12;
    srcData1[1] = 0x13;
    srcData1[2] = 0x14;
    srcData1[3] = 0x15;
    srcData1[4] = 0x16;
    srcData1[5] = 0x17;
    srcData1[6] = 0x18;
    srcData1[7] = 0x19;

    FlashDrv_ProgramPhrase(&mcu.flashDrv, testFlsAddr1, srcData1, true);
    ret = FlashDrv_CheckPhrase(&mcu.flashDrv, testFlsAddr1, srcData1);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* program phrase fail */
        ;
    }

    ret = FlashDrv_Read1sSection(&mcu.flashDrv, (uint32_t *)((uint32_t)testFlsAddr1 + 8), FLASHDRV_PHRASE_SIZE);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* target phrase is not erased */
        ;
    }
    FlashDrv_ProgramPhrase(&mcu.flashDrv, (uint32_t *)((uint32_t)testFlsAddr1 + 8), srcData1, true);
    ret = FlashDrv_CheckPhrase(&mcu.flashDrv, (uint32_t *)((uint32_t)testFlsAddr1 + 8), srcData1);
    if(ret != FLASHDRV_STATUS_SUCCESS)
    {
        /* program phrase fail */
        ;
     }

    eeeEn = FlashDrv_GetEeeEn(&mcu.flashDrv);
    FlashDrv_GetEeeRamProtection(&mcu.flashDrv, &eeeRamProtSt);
    if(eeeEn && (eeeRamProtSt == 0x0))
    {
        eeeRamRdy = FlashDrv_GetEeeRamRdy(&mcu.flashDrv);
        if(!eeeRamRdy)
        {
            FlashDrv_SetFlexRam(&mcu.flashDrv, true);
        }

        /*eee_ram data wrote */
        FlashDrv_UpdateEeeRam(&mcu.flashDrv, 0x10, srcData1, 8);
        FlashDrv_UpdateEeeRam(&mcu.flashDrv, 0x18, srcData1, 8);
        FlashDrv_UpdateEeeRam(&mcu.flashDrv, 0x28, srcData1, 8);

        /*flexram will be as system ram */
        FlashDrv_SetFlexRam(&mcu.flashDrv, false);
        FlashDrv_EraseSector(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SCTERS_RETRY);
        FlashDrv_Read1sSection(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SECTOR_SIZE);
        FlashDrv_ProgramSection(&mcu.flashDrv, testFlsAddr0, FLASHDRV_SECTOR_SIZE, srcData0);

        /*flexram will be as eee_ram, data will be that wrote before */
        FlashDrv_SetFlexRam(&mcu.flashDrv, true);
        cmpRet = DataCompare((uint8_t *)srcData1, (uint8_t *)(FLASHDRV_FLEXRAM_ADDR + 0x10), 8);
        if(cmpRet == false)
        {
            ;
        }
        cmpRet = DataCompare((uint8_t *)srcData1, (uint8_t *)(FLASHDRV_FLEXRAM_ADDR + 0x18), 8);
        if(cmpRet == false)
        {
            ;
        }
        cmpRet = DataCompare((uint8_t *)srcData1, (uint8_t *)(FLASHDRV_FLEXRAM_ADDR + 0x28), 8);
        if(cmpRet == false)
        {
            ;
        }
        FlashDrv_SetFlexRam(&mcu.flashDrv, false);
    }

    while(1)
    {
        ;
    }

}
