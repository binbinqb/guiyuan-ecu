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
#include "bsp_delay.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

volatile static uint32_t g_delay_ms = 0;

static BspDelay_CallBackType g_ptrBspDelayCallBack = NULL;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void SysTick_Handler(void)
{
    if (g_delay_ms)
    {
        g_delay_ms--;
    }

    if (g_ptrBspDelayCallBack != NULL)
    {
        g_ptrBspDelayCallBack();
    }
}

void BspDelay_Init(void)
{
    uint32_t cpuClockFrequency = 0;
    /* Set system tick clock, 1ms event */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &cpuClockFrequency);
    SysTick_Config(cpuClockFrequency / 1000u);

    NVIC_EnableIRQ(SysTick_IRQn);
}

void BspDelay_DeInit(void)
{
    SysTick->CTRL = 0x00; //Disable Systick
    SysTick->VAL  = 0X00;
    NVIC_DisableIRQ(SysTick_IRQn);
}

void BspDelay_Ms(uint32_t delay)
{
    g_delay_ms = delay;
    while (g_delay_ms)
    {
        ;
    }
}

void BspDelay_RegisterCallBack(BspDelay_CallBackType ptr)
{
    g_ptrBspDelayCallBack = ptr;
}
