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

/*! \brief Use Timeout mode in WDG default configuration
 *  \note  In the first-configuration, software must make updates
 *  within 128 bus clocks after unlocking and before WDG closing unlock window
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "drivers/cpu/cpu_drv.h"
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/* ******************************************************************************
 * the typedefs
 ******************************************************************************/

/* ******************************************************************************
 * the globals
 ******************************************************************************/

McuType           mcu;
volatile uint32_t counter = 0;

/*******************************************************************************
 * the functions
 ******************************************************************************/

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Refresh wdg */
    WdgDrv_Refresh(&mcu.wdgDrv);

    /* Initialize WDG drivers */
    WdgDrv_ConfigureType wdgConfigParams;
    WdgDrv_GetDefaultConfig(&wdgConfigParams);
    wdgConfigParams.clkSource       = WDGDRV_CLK_SRC_LPO128K;
    wdgConfigParams.winEnable       = false;
    wdgConfigParams.prescalerEnable = false;
    wdgConfigParams.enable          = true;
    wdgConfigParams.intEnable       = true;
    wdgConfigParams.updateEnable    = true;
    wdgConfigParams.stopModeEnable  = false;
    wdgConfigParams.timeoutValue    = 12800;
    wdgConfigParams.windowValue     = 1000;
    WdgDrv_Configure(&mcu.wdgDrv, &wdgConfigParams);
    NVIC_EnableIRQ(WDOG_IRQn);

    uint32_t cpuClkFreq = 0;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &cpuClkFreq);
    SysTick_Config(cpuClkFreq / 1000u);

    /* forever loop */
    for(;;)
    {
        if(counter > 10)
        {
            counter = 0;
            WdgDrv_Refresh(&mcu.wdgDrv);
        }
    }
}

void SysTick_Handler(void)
{
    counter++;
}

void WDOG_Handler(void)
{
    while(1)
    {
        counter = 12345;
    }
}
