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

/*! \brief  Set the alarm one minute later, repet interval 5s, 10 times in total.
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
static uint32_t counter  = 0;
static uint8_t  alarmCnt = 0;

ClockDrv_ModuleClkConfigType rtcClkConfig;
ClockDrv_ModuleClkConfigType rtcCntClkConfig;

ClockDrv_ModuleClkConfigType lpo32kClkConfig;

RtcDrv_ConfigType   rtcConfigParams;
RtcDrv_TimeDateType currentTimeDate;
RtcDrv_TimeDateType getCurrentTimeDate;

RtcDrv_AlarmConfigType alarmConfig;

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

static void RtcAlarmCallback(void *callbackParams)
{
    alarmCnt++;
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

    /* Initialize RTC alarm timedate config */
    alarmConfig.alarmTime.year    = 2022;
    alarmConfig.alarmTime.month   = 07;
    alarmConfig.alarmTime.day     = 13;
    alarmConfig.alarmTime.hour    = 13;
    alarmConfig.alarmTime.minutes = 04;
    alarmConfig.alarmTime.seconds = 00;

    /* Initialize RTC alarm config */
    alarmConfig.repetitionInterval = 5;
    alarmConfig.numberOfRepeats    = 10;
    alarmConfig.repeatForever      = false;
    alarmConfig.alarmIntEnable     = true;
    alarmConfig.alarmCallback      = &RtcAlarmCallback;
    alarmConfig.callbackParams     = NULL;

    RtcDrv_Configure(&mcu.rtcDrv, &rtcConfigParams);
    RtcDrv_SetTimeDate(&mcu.rtcDrv, &currentTimeDate);
    RtcDrv_StartCounter(&mcu.rtcDrv);
    RtcDrv_ConfigureAlarm(&mcu.rtcDrv, &alarmConfig);
    NVIC_EnableIRQ(RTC_Alarm_IRQn);

    /* forever loop */
    for(;;)
    {
        Delay(0x1F00);
        RtcDrv_GetCurrentTimeDate(&mcu.rtcDrv, &getCurrentTimeDate);
        counter++;
    }
}

void RTC_Handler(void)
{
    RtcDrv_IrqHandler(&mcu.rtcDrv);
}
