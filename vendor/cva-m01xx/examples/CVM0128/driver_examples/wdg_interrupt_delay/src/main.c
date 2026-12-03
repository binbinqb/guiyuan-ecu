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

/*! \brief Use Window mode in WDG configuration, refresh the value below the window
 * value for testing reset delay function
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
volatile uint32_t counter          = 0;
volatile bool     userTestResetCmd = false;

/*******************************************************************************
 * the functions
 ******************************************************************************/

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* disable default running wdg */
    WdgDrv_Disable(&mcu.wdgDrv);

    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);

    PinsDrv_SetMuxModeSel(&mcu.pta, 1, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 1, 0x1U);
    PinsDrv_WritePin(&mcu.pta, 1, 0x0U);

    ResetDrv_ConfigType resetUserConfig;
    ResetDrv_GetDefaultConfig(&resetUserConfig);
    resetUserConfig.extFltLen            = 16;
    resetUserConfig.enableExtFlt         = true;
    resetUserConfig.enableResetInterrupt = true;
    resetUserConfig.delay                = RESETDRV_RESETDELAY_514LPOCYCLES;
    ResetDrv_Configure(&mcu.resetDrv, &resetUserConfig);
    ResetDrv_EnableResetInterrupt(&mcu.resetDrv, RESETDRV_RESETINT_WDG, true);
    NVIC_EnableIRQ(RCM_IRQn);

    /* Initialize WDG drivers */
    WdgDrv_ConfigureType wdgConfigParams;
    WdgDrv_GetDefaultConfig(&wdgConfigParams);
    wdgConfigParams.clkSource       = WDGDRV_CLK_SRC_LPO128K;
    wdgConfigParams.winEnable       = true;
    wdgConfigParams.prescalerEnable = true;
    wdgConfigParams.enable          = true;
    wdgConfigParams.intEnable       = true;
    wdgConfigParams.updateEnable    = true;
    wdgConfigParams.stopModeEnable  = false;
    wdgConfigParams.timeoutValue    = 5000;
    wdgConfigParams.windowValue     = 1000;
    WdgDrv_Configure(&mcu.wdgDrv, &wdgConfigParams);

    uint32_t cpuClkFreq = 0;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &cpuClkFreq);
    SysTick_Config(cpuClkFreq / 1000u);

    /* forever loop */
    for(;;)
    {
        counter++;
    }
}

void SysTick_Handler(void)
{
    if(userTestResetCmd)
    {
        /* if user enable cmd, refresh the value below the window value
         * it will occur to reset
         */
        WdgDrv_Refresh(&mcu.wdgDrv);
    }
    else if(WdgDrv_GetCnt(&mcu.wdgDrv) > 1000)
    {
        /* refresh the value between the window value and timeout value */
        WdgDrv_Refresh(&mcu.wdgDrv);
    }
}

void RCM_Handler()
{
    PinsDrv_WritePin(&mcu.pta, 1, 0x1U);
}

void WDOG_Handler(void)
{
    while(1)
    {
        counter = 12345;
    }
}
