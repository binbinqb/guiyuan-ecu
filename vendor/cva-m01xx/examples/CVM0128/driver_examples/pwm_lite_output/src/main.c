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

/*! \brief Pwm lite output example
 *         PWM1-0@PTA0 from pwmlite0 channel0
 *         PWM1-1@PTA1 from pwmlite0 channel1
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define PWM_PERIOD_HZ     10000
#define PWM_DUTY0_PERCENT 25
#define PWM_DUTY1_PERCENT 50

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

int main(void)
{
    Mcu_Init(&mcu);

    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PWMLITE0, &clockConfig);

    /*
     * PTA0 -> PWM1-0
     * PTA1 -> PWM1-1
     */
    PinsDrv_SetMuxModeSel(&mcu.pta, 0, PINSDRV_MUX_ALT4);
    PinsDrv_SetMuxModeSel(&mcu.pta, 1, PINSDRV_MUX_ALT4);

    uint32_t apbClkFreq = 0;
    while(ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_APB, &apbClkFreq) == false)
    {
        ;
    }
    /* Configure PWM Module */
    PwmLiteDrv_ModuleConfigType moduleConfig;
    PwmLiteDrv_GetDefaultModuleConfig(&moduleConfig);
    moduleConfig.period   = apbClkFreq / PWM_PERIOD_HZ;
    moduleConfig.syncType = PWMLITEDRV_SYNC_AT_RUNNING;
    PwmLiteDrv_ModuleConfig(&mcu.pwmLiteDrv0, &moduleConfig);
    /* Configure PWM channel 0 */
    PwmLiteDrv_ChannelConfigType channelConfig;
    PwmLiteDrv_GetDefaultChannelConfig(&channelConfig);
    channelConfig.pwmMuxType.channelNumber = PWMLITEDRV_MUX_PWM0_CH0;
    channelConfig.pwmMuxType.padNumber     = PWMLITEDRV_MUX_PAD_PWM6;
    channelConfig.behavior0                = PWMLITEDRV_HIGH_AT_REACH;
    channelConfig.behavior1                = PWMLITEDRV_LOW_AT_REACH;
    channelConfig.threshold0               = 0;
    channelConfig.threshold1               = moduleConfig.period * PWM_DUTY0_PERCENT / 100;
    PwmLiteDrv_ConfigChannel(&mcu.pwmLiteDrv0, PWMLITEDRV_PWM_CH0, &channelConfig);
    /* Configure PWM channel 1 */
    PwmLiteDrv_GetDefaultChannelConfig(&channelConfig);
    channelConfig.pwmMuxType.channelNumber = PWMLITEDRV_MUX_PWM0_CH1;
    channelConfig.pwmMuxType.padNumber     = PWMLITEDRV_MUX_PAD_PWM7;
    channelConfig.behavior0                = PWMLITEDRV_HIGH_AT_REACH;
    channelConfig.behavior1                = PWMLITEDRV_TOGGLE_AT_REACH;
    channelConfig.threshold0               = 0;
    channelConfig.threshold1               = moduleConfig.period * PWM_DUTY1_PERCENT / 100;
    PwmLiteDrv_ConfigChannel(&mcu.pwmLiteDrv0, PWMLITEDRV_PWM_CH1, &channelConfig);
    /* Enable PWM Module */
    PwmLiteDrv_EnableModule(&mcu.pwmLiteDrv0);

    for(;;)
    {
        ;
    }
}
