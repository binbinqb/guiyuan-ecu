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

/*! \brief I2s slave example
 *         I2s slave receive data with interrupt enable
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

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

uint32_t i2ss_data[10] = {0};

I2ssDrv_ConfigType i2ss_config = {
    .dataResolution       = I2SSDRV_RESOLUTION_32,
    .rxFifoTriggerLevel   = 9,
    .rxFifoEmptyIntMask   = 0,
    .rxFifoOverrunIntMask = 1};

void I2S_SLV_MST_Handler(void)
{
    I2ssDrv_ReadFifoByDma(&mcu.i2ssDrv, i2ss_data, 10);
}

int main(void)
{
    Mcu_Init(&mcu);

    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.source = CLOCKDRV_SIRC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SYS, &clockConfig);

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_I2SS, &clockConfig);

    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* PTA2(SD) 3(CLK) PTD3(WS) I2SM */
    PinsDrv_SetMuxModeSel(&mcu.pta, 2, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.pta, 3, PINSDRV_MUX_ALT2);
    PinsDrv_SetMuxModeSel(&mcu.ptd, 3, PINSDRV_MUX_ALT2);

    /* init I2SS module */
    I2ssDrv_Config(&mcu.i2ssDrv, &i2ss_config);
    IrqDrv_EnableIrq(I2S_SLV_MST_IRQn);

    for(;;)
    {
    }
}
