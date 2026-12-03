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

/*! \brief This example is to show how to use the MFT module to generate the
 *         3-phase full-bridge PWM gate drive and change the duty cycle at runtime.
 *         The compare value is updated in "shadow" mode.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include "mcu.h"
#include "drivers/mft/mft_pwm/mft_pwm_drv.h"
#include "drivers/mft/mft_pwm/mft_pwm_ch.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
#define LED_OUTPUT_PORT      (&mcu.ptd)
#define LED_OUTPUT_PIN       (1)

#define PULSE_GENERATOR_PORT (&mcu.ptc)
#define PULSE_GENERATOR_PIN  (3)

#define INPUT_CAPTURE_PORT   (&mcu.ptc)
#define INPUT_CAPTURE_PIN    (2)
/*******************************************************************************
 * the globals
 ******************************************************************************/

/* Instance of MCU */
McuType mcu;
/* Instance of MFT PWM */
MftPwmDrvType mftPwm;

uint32_t counter   = 0;
uint32_t irqTicker = 0;
/*******************************************************************************
 * the functions
 ******************************************************************************/
int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);
    IrqDrv_DisableGlobalInterrupt();

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;
    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
    /* Setup the pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV, &clockConfig);

    /* Enable the clock for MFT0 */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_MFT0, &clockConfig);

    /* PORT and pins as MFT0 output */
    PinsDrv_SetMuxModeSel(&mcu.ptd, 15, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptd, 16, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 4, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_MUX_ALT2);

    MftDrv_ConfigType mftConfig;
    MftDrv_GetDefaultConfig(&mftConfig);
    /* The configuration:
     * - System clock source
     * - Up-down counting mode
     * - Pre-scale divided by 1
     * - BDM mode is 11
     */
    mftConfig.countingMode = MFTDRV_UP_DOWN_COUNTING;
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
    mftPwmChConfig.enableSecondChannelOutput = true;
    mftPwmChConfig.deadTime                  = true;
    mftPwmChConfig.enableComplementary       = true;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);
    mftPwmChConfig.hwChannelId = 2;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);
    mftPwmChConfig.hwChannelId = 4;
    MftPwmCh_Config(&mftPwm.channel[mftPwmChConfig.hwChannelId], &mftPwmChConfig);

    /* Enable interrupt */
    MftDrv_EnableInterrupts(&mcu.mftDrv0, MFTDRV_RELOAD_INT_ENABLE);
    IrqDrv_EnableIrq(MFT0_Ovf_Reload_IRQn);

    /* MFT PWM initial output */
    MftPwmDrv_SetInitOutputCmd(&mftPwm, true);

    /* Initial duty cycle 50% */
    MftPwmCh_SetChannelValue(&mftPwm.channel[0], 1500, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[2], 1500, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[4], 1500, 0);
    MftDrv_SoftWareTrigger(&mcu.mftDrv0);

    /* Enable global interrupt for configuration */
    IrqDrv_EnableGlobalInterrupt();

    /* forever loop */
    for(;;)
    {
        counter++;
    }
}

void MFT0_Ovf_Reload_Handler()
{
    irqTicker++;

    /* Change the duty of the PWM */
    /* Note that the reload point is the next CNTMIN,
     * So this is the "shadow" mode
     */
    MftPwmCh_SetChannelValue(&mftPwm.channel[0], irqTicker % 3000, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[2], irqTicker % 3000, 0);
    MftPwmCh_SetChannelValue(&mftPwm.channel[4], irqTicker % 3000, 0);
    MftDrv_SoftWareTrigger(&mcu.mftDrv0);
    /* Clear flags */
    MftDrv_ClearStatusFlags(&mcu.mftDrv0, MFTDRV_RELOAD_FLAG);
}
