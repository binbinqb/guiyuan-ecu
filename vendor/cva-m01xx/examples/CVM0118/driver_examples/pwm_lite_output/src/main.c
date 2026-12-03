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
 *         PWM2@PTE4 from pwmlite1 channel0
 *         PWM3@PTE5 from pwmlite2 channel1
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
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PWMLITE0, &clockConfig);

    /*
     * PTE4 -> PWM2
     * PTE5 -> PWM3
     */
    PinsDrv_SetMuxModeSel(&mcu.pte, 4, PINSDRV_MUX_ALT6);
    PinsDrv_SetMuxModeSel(&mcu.pte, 5, PINSDRV_MUX_ALT6);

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
    channelConfig.pwmMuxType.padNumber     = PWMLITEDRV_MUX_PAD_PWM2;
    channelConfig.behavior0                = PWMLITEDRV_HIGH_AT_REACH;
    channelConfig.behavior1                = PWMLITEDRV_LOW_AT_REACH;
    channelConfig.threshold0               = 0;
    channelConfig.threshold1               = moduleConfig.period * PWM_DUTY0_PERCENT / 100;
    PwmLiteDrv_ConfigChannel(&mcu.pwmLiteDrv0, PWMLITEDRV_PWM_CH0, &channelConfig);
    /* Configure PWM channel 1 */
    PwmLiteDrv_GetDefaultChannelConfig(&channelConfig);
    channelConfig.pwmMuxType.channelNumber = PWMLITEDRV_MUX_PWM0_CH1;
    channelConfig.pwmMuxType.padNumber     = PWMLITEDRV_MUX_PAD_PWM3;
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
