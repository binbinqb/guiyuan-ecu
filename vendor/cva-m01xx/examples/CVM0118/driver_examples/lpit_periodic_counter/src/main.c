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

/*! \brief This example is to show how to use the LPIT module to generate the
 *         periodic interrupt. And Use TriMux to generate TRGMUX_OUT signal.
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
 * the constants
 ******************************************************************************/

/*! \brief The trgmux in out mappings table for trgmux configure
 */
const TrgMuxDrv_InOutMappingType c_trgmuxInOutMappings[] = {
    {TRGMUXDRV_TRIGSOURCE_LPIT_CH0, TRGMUXDRV_TARGETMODULE_TRGMUX_OUT0, false}, /* PTA1 */
    {TRGMUXDRV_TRIGSOURCE_LPIT_CH1, TRGMUXDRV_TARGETMODULE_TRGMUX_OUT1, false}, /* PTD0 */
    {TRGMUXDRV_TRIGSOURCE_LPIT_CH2, TRGMUXDRV_TARGETMODULE_TRGMUX_OUT2, false}, /* PTA0 */
    {TRGMUXDRV_TRIGSOURCE_LPIT_CH3, TRGMUXDRV_TARGETMODULE_TRGMUX_OUT3, false}, /* PTD1 */
};
const uint16_t c_numOfTrgmuxInOutMappings = sizeof(c_trgmuxInOutMappings) / sizeof(TrgMuxDrv_InOutMappingType);

/*******************************************************************************
 * the globals
 ******************************************************************************/

uint32_t tickCh0 = 0;
uint32_t tickCh1 = 0;
uint32_t tickCh2 = 0;
uint32_t tickCh3 = 0;
uint32_t counter = 0;

/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void LPIT_Handler()
{
    if(LpitDrv_GetInterruptFlagTimerChannels(&mcu.lpitDrv, 0x01U) != 0)
    {
        tickCh0++;
        /* Clear the corresponding interrupt flag */
        LpitDrv_ClearInterruptFlagTimerChannels(&mcu.lpitDrv, 0x01U);
    }

    if(LpitDrv_GetInterruptFlagTimerChannels(&mcu.lpitDrv, 0x02U) != 0)
    {
        tickCh1++;
        /* Set high/low of PTA2 */
        PinsDrv_WritePin(&mcu.pta, 2, tickCh1 % 2);
        /* Clear the corresponding interrupt flag */
        LpitDrv_ClearInterruptFlagTimerChannels(&mcu.lpitDrv, 0x02U);
    }

    if(LpitDrv_GetInterruptFlagTimerChannels(&mcu.lpitDrv, 0x04U) != 0)
    {
        tickCh2++;
        /* Clear the corresponding interrupt flag */
        LpitDrv_ClearInterruptFlagTimerChannels(&mcu.lpitDrv, 0x04U);
    }

    if(LpitDrv_GetInterruptFlagTimerChannels(&mcu.lpitDrv, 0x08U) != 0)
    {
        tickCh3++;
        /* Clear the corresponding interrupt flag */
        LpitDrv_ClearInterruptFlagTimerChannels(&mcu.lpitDrv, 0x08U);
    }
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;
    /* Enable the gating and set LPO_128k as LPIT clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_LPO_128K;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPIT, &clockConfig);
    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* TRGMUX */
    TrgMuxDrv_ConfigType trgmuxConfig;
    trgmuxConfig.numOfInOutMappings = c_numOfTrgmuxInOutMappings;
    trgmuxConfig.inOutMapping       = c_trgmuxInOutMappings;
    TrgMuxDrv_Configure(&mcu.trgMuxDrv, &trgmuxConfig);

    /* PORT and pins as ALT7 (TRGMUX OUT) */
    PinsDrv_SetMuxModeSel(&mcu.pta, 1, PINSDRV_MUX_ALT7);
    PinsDrv_SetMuxModeSel(&mcu.ptd, 0, PINSDRV_MUX_ALT7);
    PinsDrv_SetMuxModeSel(&mcu.pta, 0, PINSDRV_MUX_ALT7);
    PinsDrv_SetMuxModeSel(&mcu.ptd, 1, PINSDRV_MUX_ALT7);

    /* Set PTA2 as GPIO*/
    PinsDrv_SetMuxModeSel(&mcu.pta, 2, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 2, 1);

    /* Configure LPIT module */
    LpitDrv_ConfigType userConfig;
    LpitDrv_GetDefaultConfig(&userConfig);
    LpitDrv_Configure(&mcu.lpitDrv, &userConfig);

    /* Configure LPIT channels */
    LpitDrv_ChannelConfigType channelConfig;
    LpitDrv_GetDefaultChannelConfig(&channelConfig);
    /* Set the configuration */
    channelConfig.timerMode             = LPITDRV_PERIODIC_COUNTER;
    channelConfig.enableStopOnInterrupt = false;
    channelConfig.enableReloadOnTrigger = false;
    channelConfig.enableStartOnTrigger  = false;
    channelConfig.isInterruptEnabled    = true;
    channelConfig.period                = 2500;
    LpitDrv_ConfigureChannel(&mcu.lpitDrv, 0, &channelConfig);
    channelConfig.period = 10000;
    LpitDrv_ConfigureChannel(&mcu.lpitDrv, 1, &channelConfig);
    channelConfig.period = 1000;
    LpitDrv_ConfigureChannel(&mcu.lpitDrv, 2, &channelConfig);
    channelConfig.period = 5000;
    LpitDrv_ConfigureChannel(&mcu.lpitDrv, 3, &channelConfig);

    /* Enable all the LPIT interrupts */
    IrqDrv_EnableIrq(LPIT_IRQn);

    /* Start counter */
    LpitDrv_StartTimerChannels(&mcu.lpitDrv, 0x0f);

    /* forever loop */
    for(;;)
    {
        counter++;
    }
}
