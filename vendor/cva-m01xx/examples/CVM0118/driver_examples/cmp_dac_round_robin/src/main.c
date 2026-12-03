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
 *
 * Configures the analog comparator to compare the input from the potentiometer
 * with the internal DAC (configured to output half of the reference voltage) and
 * CMP module run in round-robin mode with CPU standby
 *
 */

/*! \brief Configures the analog comparator to compare the input from the
 * potentiometer with the internal DAC (configured to output half of the
 * reference voltage) and CMP module run in round-robin mode with CPU STOP
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define STOP_TIME_CYCLE (100000)
/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

volatile uint32_t counter = 0;

/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void CMP_Handler()
{

    /* Enable the gating and set clock_APB as CMP0 clock source for working register */
    ClockDrv_ModuleClkConfigType clockConfig;
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_CORE;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMP, &clockConfig);

    /* Clear CMP0 input flags */
    CmpDrv_ClearInputFlags(&mcu.cmpDrv);

    /* Relocation the CMP0 pre-set state */
    CmpDrv_SetChannelPreState(&mcu.cmpDrv, 0x3);

    /* Enable the gating and set clock_LPTMR as CMP0 clock source for running in STOP */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_LPTMR;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMP, &clockConfig);
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Enable the gating and set LPO_128k as LPITMR clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_LPO_128K;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPTMR, &clockConfig);

    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /*Set PTA0, PTA1 as an analog pin*/
    PinsDrv_SetMuxModeSel(&mcu.pta, 0, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.pta, 1, PINSDRV_PIN_DISABLED);

    /* Set PTA11 as GPIO,LED blue*/
    PinsDrv_SetMuxModeSel(&mcu.pta, 11, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 11, 1);
    PinsDrv_WritePins(&mcu.pta, 0);

    /* Set PTD16 as CMP RRT*/
    PinsDrv_SetMuxModeSel(&mcu.ptd, 16, PINSDRV_MUX_ALT5);

    /* Configure LPTMR module */
    LptmrDrv_ConfigType lptmrCfg;
    LptmrDrv_GetDefaultConfig(&lptmrCfg);
    lptmrCfg.compareValue = 10000;
    LptmrDrv_Configure(&mcu.lptmrDrv, &lptmrCfg);
    LptmrDrv_Enable(&mcu.lptmrDrv, true);

    /* Enable the gating and set clock_APB as CMP0 clock source for configuring */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_CORE;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMP, &clockConfig);

    /* Configure CMP module */
    CmpDrv_ConfigType cmpCfg;
    CmpDrv_GetDefaultConfig(&cmpCfg);

    /*! \note Advise to make posInputMux unequal to negInputMux when using round-robin */
    cmpCfg.dacCfg.dacVoltScale   = 50;                 /* Configuration of DAC */
    cmpCfg.muxCfg.posInputMux    = CMPDRV_CHANNEL_IN0; /* This will be ignored when posPortMux or negPortMux choose DAC */
    cmpCfg.muxCfg.negInputMux    = CMPDRV_CHANNEL_IN7; /* This will be ignored when posPortMux or negPortMux choose DAC */
    cmpCfg.normalCfg.triggerMode = CMP_NO_EVENT;       /* Comparator output interrupts are disabled OR no event occurred */
    cmpCfg.rrCfg.intrEnable      = true;               /* Round - Robin interrupt enable,it trigger when CHnF setting */
    cmpCfg.rrCfg.fixedMuxPort    = CMPDRV_FXMP_MINUS;  /* The Minus port is fixed. Only the inputs to the Plus port are swept in each round */
    cmpCfg.rrCfg.fixedChnSel     = CMPDRV_CHANNEL_IN0; /* This will be ignored when posPortMux or negPortMux choose DAC */
    cmpCfg.rrCfg.sampleCnt       = 3;                  /* The sampling takes place 3 round-robin clock cycles after the next cycle of the round-robin clock */
    cmpCfg.rrCfg.initDelayCnt    = 3;                  /* Comparator and DAC initialization delay 3 cmp's clock*/
    cmpCfg.rrCfg.channelState    = 0x3;                /* Enable channel0 channel 1*/
    cmpCfg.rrCfg.channelPreState = 0x3;                /* The pre-set state of channel_0,channel_1 is 0 */
    CmpDrv_ConfigureTriggerMode(&mcu.cmpDrv, &cmpCfg);
    CmpDrv_SetCmpState(&mcu.cmpDrv, true); /* Enable CMP*/

    /* Enable the gating and set clock_LPTMR as CMP0 clock source for running in STANDBY */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_LPTMR;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMP, &clockConfig);

    /* Enable interrupt */
    IrqDrv_EnableIrq(CMP_IRQn);

    /* forever loop */
    for(;;)
    {
        counter++;

        PinsDrv_TogglePin(&mcu.pta,11);

        if(counter > STOP_TIME_CYCLE)
        {
            /* Counter-reset */
            counter = 0;

            /* Into STOP*/
            PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STOP);
        }
    }
}
