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

/*! \brief verify backdoor key
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define GPIO_INPUT                ( 0 )
#define GPIO_OUTPUT               ( 1 )

#define FLSVRYKEY_TRG_PORT        (mcu.ptb)
#define FLSVRYKEY_TRG_PIN         (5u)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

uint32_t flsVryKeyTrgCnt;
/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void PORT_Handler(void)
{
    if((PinsDrv_GetPortIntFlag(&FLSVRYKEY_TRG_PORT) >> FLSVRYKEY_TRG_PIN) & 0x1)
    {
        PinsDrv_ClearPinIntFlagCmd(&FLSVRYKEY_TRG_PORT, FLSVRYKEY_TRG_PIN);
        flsVryKeyTrgCnt ++;
    }
}

static void flsVryKeyTrgPortInit(void)
{
    PinsDrv_FilterConfigType filterConfig;
    uint32_t sysClkFreq = 0;
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable PORT clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);

    clockConfig.source = CLOCKDRV_APB;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB_FLT, &clockConfig);

    PinsDrv_SetMuxModeSel(&FLSVRYKEY_TRG_PORT, FLSVRYKEY_TRG_PIN, PINSDRV_MUX_AS_GPIO);

    /* config digital filter */
    filterConfig.width = 0x1F;
    PinsDrv_ConfigDigitalFilter(&FLSVRYKEY_TRG_PORT, &filterConfig);

    /* set direction */
    PinsDrv_SetPinDirection(&FLSVRYKEY_TRG_PORT, FLSVRYKEY_TRG_PIN, GPIO_INPUT);

    /* config interrupt */
    PinsDrv_SetPinIntSel(&FLSVRYKEY_TRG_PORT, FLSVRYKEY_TRG_PIN, PINSDRV_INT_FALLING_EDGE);

    /* enable irq */
    NVIC_EnableIRQ(PORT_IRQn);
}

int main(void)
{
    /* Write your local variable definition here */
    static FlashDrv_ConfigType flashConfig;
    static uint8_t flashBackDoorKey[8]  =
    {
      0x27, 0xC0, 0x8F, 0xD2, 0xA0, 0xD3, 0x4D, 0xDC  //flash Back Door Key is same as phrase0 in FLASHDRV_INFORG0
    };
    flsVryKeyTrgCnt = 0;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    flsVryKeyTrgPortInit();

    /* forever loop */
    while(1)
    {
        if(flsVryKeyTrgCnt >= 3)
        {
            FlashDrv_VerifyUserKey(&mcu.flashDrv, &flashBackDoorKey[0]);
            flsVryKeyTrgCnt = 0;
        }
    }
}

