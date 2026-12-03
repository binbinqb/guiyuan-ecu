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

/*! \brief  Configure the rtc second interrupt function, 1hz freq.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/* ******************************************************************************
 * the typedefs
 ******************************************************************************/

/* ******************************************************************************
 * the globals
 ******************************************************************************/

McuType         mcu;
static uint32_t counter    = 0;
static uint8_t  secondsCnt = 0;

ClockDrv_ModuleClkConfigType rtcClkConfig;
ClockDrv_ModuleClkConfigType rtcCntClkConfig;

ClockDrv_ModuleClkConfigType lpo32kClkConfig;

RtcDrv_ConfigType   rtcConfigParams;
RtcDrv_TimeDateType currentTimeDate;
RtcDrv_TimeDateType getCurrentTimeDate;

RtcDrv_SecondsIntConfigType secondsIntConfig;

/*******************************************************************************
 * the functions
 ******************************************************************************/

static void Delay(volatile uint32_t count)
{
    while(count--)
    {
        ;
    }
}

static void RtcSecondsCallback(void *callbackParams)
{
    secondsCnt++;
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    lpo32kClkConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPO_32K, &lpo32kClkConfig);

    rtcClkConfig.gating = true;
    rtcClkConfig.source = CLOCKDRV_LPO_32K;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_RTC, &rtcClkConfig);

    rtcCntClkConfig.gating = true;
    rtcCntClkConfig.source = CLOCKDRV_RTC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_RTC_CNT, &rtcCntClkConfig);

    /* Initialize RTC drivers */
    RtcDrv_GetDefaultConfig(&rtcConfigParams);

    /* Initialize RTC current timedate config */
    currentTimeDate.year    = 2022;
    currentTimeDate.month   = 07;
    currentTimeDate.day     = 13;
    currentTimeDate.hour    = 13;
    currentTimeDate.minutes = 03;
    currentTimeDate.seconds = 00;

    /*Initialize RTC seconds interrupt config*/
    secondsIntConfig.secondIntConfig = RTCDRV_SECOND_INT_1HZ;
    secondsIntConfig.secondIntEnable = true;
    secondsIntConfig.secondsCallback = &RtcSecondsCallback;
    secondsIntConfig.callbackParams  = NULL;

    RtcDrv_Configure(&mcu.rtcDrv, &rtcConfigParams);
    RtcDrv_SetTimeDate(&mcu.rtcDrv, &currentTimeDate);
    RtcDrv_ConfigureSecondsInt(&mcu.rtcDrv, &secondsIntConfig);
    NVIC_EnableIRQ(RTC_Seconds_IRQn);
    RtcDrv_StartCounter(&mcu.rtcDrv);

    /* forever loop */
    for(;;)
    {
        Delay(0x1F00);
        RtcDrv_GetCurrentTimeDate(&mcu.rtcDrv, &getCurrentTimeDate);
        counter++;
    }
}

void RTC_Seconds_Handler(void)
{
    RtcDrv_SecondsIrqHandler(&mcu.rtcDrv);
}
