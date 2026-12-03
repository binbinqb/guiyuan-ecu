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

/*! \brief main implementation: use this 'C' sample to create your own application
 * the config.c can generate by CVA_MCU_SDK_CodeGen
 */
 
/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "config.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/

int main(void)
{
    /* Disable global interrupt */
    IrqDrv_DisableGlobalInterrupt();

    /* MCU init */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Enable the clock for ADC */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 4;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ADC, &clockConfig);

    /* Configure all modules */
    ConfigureModules();

    /* Enable global interrupt */
    IrqDrv_EnableGlobalInterrupt();

    /* Forever loop */
    for(;;)
    {
      ;
    }
}
