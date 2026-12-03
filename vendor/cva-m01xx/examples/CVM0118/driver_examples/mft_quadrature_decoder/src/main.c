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

/*! \brief This example is to show how to use the MFT module to obtain quadrature
 * signal, In this mode, the phase A and B input signals control the MFT counter
 * direction. Pin11 of PortD as phase A, Pin10 of PortD as Phase B.
 */
/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"
#include "drivers/mft/mft_qd/mft_qd_drv.h"
#include "drivers/mft/mft_pwm/mft_pwm_drv.h"
#include "drivers/mft/mft_pwm/mft_pwm_ch.h"
/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/* Instance of MCU */
McuType mcu;

MftQdDrvType       mftQd;
MftQdDrv_StateType stateType;
/* Instance of MFT PWM */
MftPwmDrvType mftPwm;

uint32_t qdOverflowCounter = 0;
uint32_t counter           = 0;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void MFT1_Ovf_Reload_Handler()
{
    qdOverflowCounter++;

    /* Clear flag */
    MftDrv_ClearStatusFlags(&mcu.mftDrv1, MFTDRV_TIME_OVER_FLOW_FLAG);
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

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
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_MFT1, &clockConfig);

    /* PORT and pins as ALT3 (quadrature decoder input) */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 6, PINSDRV_MUX_ALT6);
    PinsDrv_SetMuxModeSel(&mcu.ptc, 7, PINSDRV_MUX_ALT6);

    /* Power supply output pin of encoder*/
    PinsDrv_SetMuxModeSel(&mcu.pte, 3, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pte, 3, 1);
    PinsDrv_WritePin(&mcu.pte, 3, 1);

    MftDrv_ConfigType mftConfig;
    MftDrv_GetDefaultConfig(&mftConfig);
    MftDrv_Config(&mcu.mftDrv1, &mftConfig);

    MftQdDrv_Init(&mftQd, &mcu.mftDrv1);

    MftQdDrv_ConfigType mftQdDrvConfig;
    MftQdDrv_GetDefaultConfig(&mftQdDrvConfig);

    /* Encoder PPR: 1000 */
    mftQdDrvConfig.maxVal     = 3999;
    mftQdDrvConfig.initialVal = 0;
    MftQdDrv_ConfigAndStart(&mftQd, &mftQdDrvConfig);

    MftDrv_EnableInterrupts(&mcu.mftDrv1, MFTDRV_TIME_OVERFLOW_INT_ENABLE);
    IrqDrv_EnableIrq(MFT1_Ovf_Reload_IRQn);

    /* forever loop */
    for(;;)
    {
        counter++;
        MftQdDrv_GetState(&mftQd, &stateType);
    }
}
