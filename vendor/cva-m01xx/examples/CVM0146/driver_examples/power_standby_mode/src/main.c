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

/*! \brief Power mode example -- standby mode
 *         PTA12 use as wakeup pin with falling edge
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include "drivers/cpu/startup/system_M014x.h"
/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

PowerDrvPowerModeType pri_power_mode;

uint32_t test_counter = 0;

void PORTA_Handler(void)
{
    test_counter++;
    PinsDrv_ClearPinIntFlagCmd(&mcu.pta, 12);
}

int main(void)
{
    Mcu_Init(&mcu);

    ClockDrv_ModuleClkConfigType clockConfig;

    clockConfig.source = CLOCKDRV_FIRC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SYS, &clockConfig);

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* PTA GPIO*/
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPullSel(&mcu.pta, 12, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_SetPinIntSel(&mcu.pta, 12, PINSDRV_INT_FALLING_EDGE);
    IrqDrv_EnableIrq(PORTA_IRQn);

    PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION);

    /* Reconfigure the system clock and reconfigure the required peripherals after from standby mode. */
    SystemInit();

    PowerDrv_ReleasePadKeep(&mcu.powerDrv);

    pri_power_mode = PowerDrv_GetPreviousPmcMode(&mcu.powerDrv);

    PowerDrv_ClrPreviousPmcMode(&mcu.powerDrv);

    for(;;)
    {
        ;
    }
}
