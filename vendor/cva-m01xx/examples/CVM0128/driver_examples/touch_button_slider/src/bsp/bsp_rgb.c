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

/*******************************************************************************
 * the includes
 ******************************************************************************/

/*******************************************************************************
 * the defines
 ******************************************************************************/

#include "bsp_rgb.h"
#include "drivers/mft/mft_pwm/mft_pwm_drv.h"
#include "drivers/mft/mft_pwm/mft_pwm_ch.h"

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
/* Instance of MFT PWM */
MftPwmDrvType mftPwm;

static uint16_t g_dutyCycleValue = 3000;

/*******************************************************************************
 * the functions
 ******************************************************************************/
void MFT0_Ovf_Reload_Handler()
{
    /* Change the duty of the PWM */
    /* Note that the reload point is the next CNTMIN,
     * So this is the "shadow" mode
     */
    MftPwmCh_SetChannelValue(&mftPwm.channel[0], g_dutyCycleValue, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[1], g_dutyCycleValue, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[2], g_dutyCycleValue, 0);
    MftDrv_SoftWareTrigger(&mcu.mftDrv0);
    /* Clear flags */
    MftDrv_ClearStatusFlags(&mcu.mftDrv0, MFTDRV_RELOAD_FLAG);
}
void BspRgb_Init(void)
{
    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Enable the clock for MFT0 */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_MFT0, &clockConfig);

    /* PORT and pins as MFT0 output */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 0, PINSDRV_MUX_ALT4);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 1, PINSDRV_MUX_ALT4);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 2, PINSDRV_MUX_ALT4);

    MftDrv_ConfigType mftConfig;
    MftDrv_GetDefaultConfig(&mftConfig);
    /* The configuration:
     * - System clock source
     * - Up-down counting mode
     * - Pre-scale divided by 1
     * - BDM mode is 11
     */
    mftConfig.countingMode = MFTDRV_UP_DOWN_COUNTING;
    mftConfig.prescaler = MFTDRV_PRESCALE_DIV_BY_128; 
    MftDrv_Config(&mcu.mftDrv0, &mftConfig);

    /* Construct MFT PWM */
    MftPwmDrv_Init(&mftPwm, &mcu.mftDrv0);
    /* MFT PWM configuration */
    MftPwmDrv_ConfigType mftPwmDrvConfig;
    MftPwmDrv_GetDefaultConfig(&mftPwmDrvConfig);
    /* The configuration:
     * - Max count is = 3000, in up-down mode this indicates the half period
     * - Software sync
     * - fault disabled
     * - dead time pre-scale is 1/16, dead-time counter is 11
     *   so dead time is 11/(system clock frequency/16),
     *   when system clock is 120M HZ, dead time is about 1.467us
     */
    mftPwmDrvConfig.periodValue                = 3000;
    mftPwmDrvConfig.deadTimeCount              = 11;
    mftPwmDrvConfig.deadTimePrescaler          = MFTPWMDRV_DEADTIME_DIVID_BY_16;
    mftPwmDrvConfig.syncMethod.minLoadingPoint = true;
    MftPwmDrv_Config(&mftPwm, &mftPwmDrvConfig);

    MftPwmCh_ConfigType mftPwmChConfig;
    MftPwmCh_GetDefaultConfig(&mftPwmChConfig);
    /* The configuration:
     * - channel pair (0, 1), (2, 3), (4, 5) used
     * - pulse mode : set on match when counting up
     * - second channel output enable
     * - complementary mode
     * - dead-time enable, only available in complementary mode
     */
    mftPwmChConfig.hwChannelId               = 0;
    mftPwmChConfig.pulseMode                 = MFTPWMCH_SET_ON_MATCH_UP;
    mftPwmChConfig.enableSecondChannelOutput = false;
    mftPwmChConfig.deadTime                  = true;
    mftPwmChConfig.enableComplementary       = true;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);
    mftPwmChConfig.hwChannelId = 1;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);
    mftPwmChConfig.hwChannelId = 2;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);

    /* Enable interrupt */
    MftDrv_EnableInterrupts(&mcu.mftDrv0, MFTDRV_RELOAD_INT_ENABLE);
    IrqDrv_EnableIrq(MFT0_Ovf_Reload_IRQn);

    /* MFT PWM initial output */
    MftPwmDrv_SetInitOutputCmd(&mftPwm, true);

    /* Initial duty cycle 50% */
    MftPwmCh_SetChannelValue(&mftPwm.channel[0], 3000, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[1], 3000, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[2], 3000, 0);
    MftDrv_SoftWareTrigger(&mcu.mftDrv0);

    /* Enable global interrupt for configuration */
    IrqDrv_EnableGlobalInterrupt();
}

void BspRgb_SetBrightness(uint8_t brightness)
{
    // 0: 3000
    // 1: 2750
    // 2: 2500
    // 3: 2250
    // 4: 2000
    //g_dutyCycleValue = 3000 - 125 * brightness;
    g_dutyCycleValue = (300 - brightness) * 10UL;
}