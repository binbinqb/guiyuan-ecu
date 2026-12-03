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

/* secure Configuration field: default value;
 * supposed to be programmed into Inforegion 0 phrase 0-4   */
uint8_t flashCfgSecInfo[40]  =
{
  0x27, 0xC0, 0x8F, 0xD2, 0xA0, 0xD3, 0x4D, 0xDC,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFE, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/* secure boot Configuration field: default value;
 * supposed to be programmed into Inforegion 0 phrase 64-65  */
uint8_t flashCfgSecBtInfo[16]  =
{
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/* eee Configuration field: default value;
 * supposed to be programmed into Inforegion 2 phrase 0*/
uint8_t flashCfgEeeInfo[8] =
{
  0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/*******************************************************************************
 * the functions
 ******************************************************************************/

int main(void)
{
    /* Write your local variable definition here */
    static FlashDrv_ConfigType flashConfig;
 
    /* Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    /*Erase all flash. !!! NOTE: make sure code executed in Sram */
    FlashDrv_EraseAllBlockUnsecure(&mcu.flashDrv);

    /*After EraseAllBlockUnsecure/EraseAllBlock/MDMAP mass_erase, should program flashCfgSecInfo,flashCfgSecBtInfo*/

    /*NOTE: please make sure the correction/adaptation of the data in flashCfgSecInfo,flashCfgSecBtInfo */
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 0, &flashCfgSecInfo[0]);
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 1, &flashCfgSecInfo[8]);
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 2, &flashCfgSecInfo[16]);
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 3, &flashCfgSecInfo[24]);
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 4, &flashCfgSecInfo[32]);

    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 64, &flashCfgSecBtInfo[0]);
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 65, &flashCfgSecBtInfo[8]);

    /*After EraseAllBlockUnsecure/EraseAllBlock/MDMAP mass_erase, should program flashCfgEeeInfo*/

    /*NOTE: please make sure the correction/adaptation of the data in flashCfgEeeInfo */
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG2, 0, &flashCfgEeeInfo[0]);

    while(1)
    {
        ;
    }

}
