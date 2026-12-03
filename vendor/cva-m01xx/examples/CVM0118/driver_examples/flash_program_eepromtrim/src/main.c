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

uint8_t flashCfgEeeInfo[8] =
{
  0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/*******************************************************************************
 * the functions
 ******************************************************************************/
int main(void)
{
    /* Write your local variable definition here */
    FlashDrv_ConfigType flashConfig;
    FlashDrvType   flashDrv;
    bool           toCfgEee;

    /* Initialize Flash driver */
    FlashDrv_Init(&flashDrv, FTFC, SCG0);
    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&flashDrv, &flashConfig);

    /*NOTE: if the eeetrim programmed, dflash cannot be accessed by software*/
    toCfgEee = false;
    if(toCfgEee)
    {
        FlashDrv_ProgramInfoRegion(&flashDrv, FLASHDRV_INFORG0, 0, &flashCfgEeeInfo[0]);
    }

    while(1)
    {
        ;
    }

}
