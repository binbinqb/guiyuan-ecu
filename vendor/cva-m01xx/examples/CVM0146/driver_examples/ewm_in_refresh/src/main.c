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

/*! \brief  Trigger EWM_Handler for OUTPUT_EWM_IN_B high level
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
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

McuType         mcu;
static uint32_t counter = 0;

ClockDrv_ModuleClkConfigType ewmClkConfig;
ClockDrv_ModuleClkConfigType lpo32kClkConfig;
ClockDrv_ModuleClkConfigType portAClkConfig;

EwmDrv_ConfigType ewmConfigParams;

#define OUTPUT_EWM_OUT_B (17)
#define OUTPUT_EWM_IN_B  (14)

/*******************************************************************************
 * the functions
 ******************************************************************************/

static void Delay(volatile uint32_t count)
{
    while(count--)
    {
        ;
    }
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    portAClkConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &portAClkConfig);

    lpo32kClkConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPO_32K, &lpo32kClkConfig);

    ewmClkConfig.gating = true;
    ewmClkConfig.source = CLOCKDRV_LPO_32K;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_EWM, &ewmClkConfig);

    /* Initialize EWM out_b pin */
    PinsDrv_SetMuxModeSel(&mcu.pta, OUTPUT_EWM_OUT_B, PINSDRV_MUX_ALT4);
    /* Initialize EWM in_b pin */
    PinsDrv_SetMuxModeSel(&mcu.pta, OUTPUT_EWM_IN_B, PINSDRV_MUX_ALT4);

    /* Initialize EWM drivers */
    EwmDrv_GetDefaultConfig(&ewmConfigParams);
    ewmConfigParams.interruptEnable = true;
    ewmConfigParams.prescaler       = 251U;
    ewmConfigParams.compareLow      = 0U;
    ewmConfigParams.compareHigh     = 254U;
    ewmConfigParams.assertLogic     = EWMDRV_IN_ASSERT_ON_LOGIC_ONE;
    EwmDrv_Configure(&mcu.ewmDrv, &ewmConfigParams);
    NVIC_EnableIRQ(EWM_IRQn);

    /* forever loop */
    for(;;)
    {
        Delay(0x1F00);
        EwmDrv_Refresh(&mcu.ewmDrv);
        counter++;
    }
}

void EWM_Handler(void)
{
    while(1)
    {
        counter = 0x00000000;
    }
}
