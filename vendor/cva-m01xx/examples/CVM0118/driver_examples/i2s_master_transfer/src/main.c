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

/*! \brief I2s master example
 *         I2s transfer data with interrupt enable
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

uint32_t i2sm_data[10] = {0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666, 0x77777777, 0x88888888, 0x99999999, 0xaaaaaaaa};

I2smDrv_ConfigType i2sm_config = {
    .dataResolution       = I2SMDRV_RESOLUTION_32,
    .sclkGateCycle        = I2SMDRV_NO_CLOCK_GATE,
    .wsCycle              = I2SMDRV_CLOCK_CYCLES_32,
    .txFifoTriggerLevel   = 0,
    .txFifoEmptyIntMask   = 0,
    .txFifoOverrunIntMask = 1};

uint32_t i2s_int_counter = 0;

void I2S_SLV_MST_Handler(void)
{
    I2smDrv_FillFifoByDma(&mcu.i2smDrv, i2sm_data, 10);
    i2s_int_counter++;
}

int main(void)
{
    Mcu_Init(&mcu);

    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.source = CLOCKDRV_SIRC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SYS, &clockConfig);

    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC;
    clockConfig.div    = 63;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_I2SM, &clockConfig);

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

    /* init I2SM module */
    I2smDrv_Config(&mcu.i2smDrv, &i2sm_config);
    I2smDrv_FillFifoByDma(&mcu.i2smDrv, i2sm_data, 10);
    IrqDrv_EnableIrq(I2S_SLV_MST_IRQn);
    I2smDrv_StartTransmit(&mcu.i2smDrv);

    for(;;)
    {
    }
}
