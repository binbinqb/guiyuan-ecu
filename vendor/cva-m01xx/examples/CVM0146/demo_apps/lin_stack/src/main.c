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

/*! \brief a lin stack demo
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include "mcu.h"
#include "lin_type.h"
#include "lin_driver.h"
#include "lin_if.h"
#include "lin_schedule.h"
#include "lin_cfg.h"
#include "lin_com.h"
#include "lin_nm.h"
#include "lin_schedule_cfg.h"


/*******************************************************************************
 * the defines
 ******************************************************************************/
 #define BTN_PRESS_CNT      30u

/* TODO: Debug test */
#define SLAVE_NODE_ID       1u

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType           mcu;
volatile uint32_t gSystick1msEvent = 0, gSystick1msCnt = 0, gTestRunCnt = 0, gTestIoEn = 0, gSysTick1sCnt = 0, testCounter = 0;
uint32_t          gCpuClockFrequency = 0;
uint8_t           s2PressTimeCnt = 0, s3PressTimeCnt = 0, s4PressTimeCnt = 0;
uint8_t           s2PressCnt = 0, s3PressCnt = 0, s4PressCnt = 0;
uint8_t           s2Key = 0, s3Key = 0, s4Key = 0, s2KeyPrev = 0, s3KeyPrev = 0, s4KeyPrev = 0;
uint8_t           switchScheduleReq = 0, targetScheduleTblIdx = 0;
uint8_t           blueLed = 0, redLed = 0, greenLed = 0;

uint8_t           sleepIndication = 0;


const LinIf_CallBackFuncListType LinIf_CallBackFuncList = {
    
    .pLinIf_InitFunction              = LinDrv_Init,
    .pLinIf_DeInitFunction            = LinDrv_DeInit,
    .pLinIf_ResetFunction             = LinDrv_Reset,
    .pLinIf_SendFrameFunction         = LinDrv_SendFrame,
    .pLinIf_SendWakeUpSignalFunction  = LinDrv_SendWakeUpSignal,
    .pLinIf_GetWakeupSignalFunction   = LinDrv_GetWakeupSignal,
    .pLinIf_CalculateChecksumFunction = LinDrv_CalculateChecksum
};

Lin_FrameDataType Lin_FrameData[LINSCHCFG_PID_IDX_NUM];

/*******************************************************************************
 * the functions
 ******************************************************************************/

void SysTick_Handler(void)
{
    gSystick1msEvent++;
}

int main(void)
{
    IrqDrv_DisableGlobalInterrupt();

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    /* Setup the SOSC */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);

    /* Setup the SOSC_DIV2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &clockConfig);
    /* Setup the Pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* SOSC_DIV2 For Uart2 module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV2;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART0, &clockConfig);

    /* Set system tick clock, 1ms event */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &gCpuClockFrequency);
    SysTick_Config(gCpuClockFrequency / 1000u);
    IrqDrv_EnableIrq(SysTick_IRQn);

    /* S4 */
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_AS_GPIO); 
    PinsDrv_SetPinDirection(&mcu.pta, 12, 0);                
    PinsDrv_SetPullSel(&mcu.pta, 12, PINSDRV_INTERNAL_PULL_UP);
    /* S3 */
    PinsDrv_SetMuxModeSel(&mcu.pta, 13, PINSDRV_MUX_AS_GPIO); 
    PinsDrv_SetPinDirection(&mcu.pta, 13, 0);                 
    PinsDrv_SetPullSel(&mcu.pta, 13, PINSDRV_INTERNAL_PULL_UP);
    /* S2 */
    PinsDrv_SetMuxModeSel(&mcu.pta, 14, PINSDRV_MUX_AS_GPIO); 
    PinsDrv_SetPinDirection(&mcu.pta, 14, 0);                 
    PinsDrv_SetPullSel(&mcu.pta, 14, PINSDRV_INTERNAL_PULL_UP);

    PinsDrv_SetMuxModeSel(&mcu.ptd, 3, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptd, 3, 1);
    PinsDrv_SetPullSel(&mcu.ptd, 3, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.ptd, 3, 1);

    PinsDrv_SetMuxModeSel(&mcu.pta, 17, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 17, 1);
    PinsDrv_SetPullSel(&mcu.pta, 17, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.pta, 17, 1);

    PinsDrv_SetMuxModeSel(&mcu.ptd, 1, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptd, 1, 1);
    PinsDrv_SetPullSel(&mcu.ptd, 1, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.ptd, 1, 0);

    LinCom_Init((Lin_FrameDataType*)&Lin_FrameData, LINSCHCFG_PID_IDX_NUM);
    LinIf_CallbackInit(&LinIf_CallBackFuncList);

    LinNm_Init(gCpuClockFrequency);
    LinSchedule_TblInit(&LinScheduleCfg_TblInfo);
#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
    LinSchedule_SetDefaultScheduleTblIdx(LINCFG_MASTER_CH_IDX, LINSCHCFG_TBL_IDX_NORMAL_0);
#endif

    IrqDrv_EnableGlobalInterrupt();

    while(1)
    {
        if(gSystick1msEvent > 0u)
        {
            gSystick1msEvent--;
            gSystick1msCnt++;
            gSysTick1sCnt++;

            testCounter++;
            LinIf_MainFunction(0);
            LinCom_MainFunction(0);

#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
            if((LinNm_GetComMode() >= LINNM_MODE_RUNNING) && (LinNm_GetComMode() < LINNM_MODE_SLEEP_READY))
            {
                LinSchedule_MainFunction(0);
            }
#endif
            LinNm_MainFunction();

            if(LinNm_GetComMode() == LINNM_MODE_SLEEP)
            {
                if(gSystick1msCnt >= 1000u)
                {
                    gSystick1msCnt = 0;
#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
                    if(blueLed == 0 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 0;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 0);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 1;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 1)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 0;
                        redLed   = 0;
                        greenLed = 0;
                    }
#else
                    if(sleepIndication == 0)
                    {
                        sleepIndication = 1;
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                    }
                    else
                    {
                        sleepIndication = 0;
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                    }
#endif
                }
            }
            else
            {
                if(gSystick1msCnt >= 300u)
                {
                    gSystick1msCnt = 0;

                    #if LINCFG_NODE_USED == LINCFG_NODE_MASTER
                    if(blueLed == 0 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 0;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 0);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 1;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 1)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 0;
                        redLed   = 0;
                        greenLed = 0;
                    }
#else
                    if(sleepIndication == 0)
                    {
                        sleepIndication = 1;
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                    }
                    else
                    {
                        sleepIndication = 0;
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                    }
#endif
                }
            }
            
            if(PinsDrv_ReadPin(&mcu.pta, 12) == 0u)
            {
                s2PressTimeCnt++;
                if(s2PressTimeCnt >= BTN_PRESS_CNT)
                {
                    s2Key = 1;
                }
            }
            else
            {
                s2PressTimeCnt = 0;
                s2Key      = 0;
                s2KeyPrev = 0;
            }

            if(PinsDrv_ReadPin(&mcu.pta, 13) == 0u)
            {
                s3PressTimeCnt++;
                if(s3PressTimeCnt >= BTN_PRESS_CNT)
                {
                    s3Key = 1;
                }
            }
            else
            {
                s3PressTimeCnt = 0;
                s3Key      = 0;   
                s3KeyPrev = 0;
            }

            if(PinsDrv_ReadPin(&mcu.pta, 14) == 0u)
            {
                s4PressTimeCnt++;
                if(s4PressTimeCnt >= BTN_PRESS_CNT)
                {
                    s4Key = 1;
                }
            }
            else
            {
                s4PressTimeCnt = 0;
                s4Key = 0;
                s4KeyPrev = 0;
            }

            if (s4Key != s4KeyPrev)
            {
                if(s4Key != 0u)
                {
                    
                }

                s4PressCnt++;
            }

           if(s3Key != s3KeyPrev)
            {
                if(s3Key != 0u)
                {
                    
                }

                s3PressCnt++;
            }

           if(s2Key != s2KeyPrev)
            {
                if(s2Key != 0u)
                {
                    
                }
                s2PressCnt++;
            }

#if LINCFG_NODE_USED == LINCFG_NODE_MASTER

            Lin_FrameData[0].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[0].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[0].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[1].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[1].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[1].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[3].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[3].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[3].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[2].poyload.byteData[0] = Lin_FrameData[9].poyload.byteData[0];
            Lin_FrameData[2].poyload.byteData[1] = Lin_FrameData[9].poyload.byteData[1];
            Lin_FrameData[2].poyload.byteData[2] = Lin_FrameData[9].poyload.byteData[2];

            Lin_FrameData[2].poyload.byteData[3] = Lin_FrameData[17].poyload.byteData[0];
            Lin_FrameData[2].poyload.byteData[4] = Lin_FrameData[17].poyload.byteData[1];
            Lin_FrameData[2].poyload.byteData[5] = Lin_FrameData[17].poyload.byteData[2];

            Lin_FrameData[5].poyload.byteData[0] = Lin_FrameData[25].poyload.byteData[0];
            Lin_FrameData[5].poyload.byteData[1] = Lin_FrameData[25].poyload.byteData[1];
            Lin_FrameData[5].poyload.byteData[2] = Lin_FrameData[25].poyload.byteData[2];

            Lin_FrameData[5].poyload.byteData[3] = Lin_FrameData[22].poyload.byteData[0];
            Lin_FrameData[5].poyload.byteData[4] = Lin_FrameData[22].poyload.byteData[1];
            Lin_FrameData[5].poyload.byteData[5] = Lin_FrameData[22].poyload.byteData[2];

            Lin_FrameData[4].poyload.byteData[0] = Lin_FrameData[31].poyload.byteData[0];
            Lin_FrameData[4].poyload.byteData[1] = Lin_FrameData[31].poyload.byteData[1];
            Lin_FrameData[4].poyload.byteData[2] = Lin_FrameData[31].poyload.byteData[2];

            Lin_FrameData[4].poyload.byteData[3] = Lin_FrameData[30].poyload.byteData[0];
            Lin_FrameData[4].poyload.byteData[4] = Lin_FrameData[30].poyload.byteData[1];
            Lin_FrameData[4].poyload.byteData[5] = Lin_FrameData[30].poyload.byteData[2];

            Lin_FrameData[6].poyload.byteData[0] = Lin_FrameData[23].poyload.byteData[0];
            Lin_FrameData[6].poyload.byteData[1] = Lin_FrameData[23].poyload.byteData[1];
            Lin_FrameData[6].poyload.byteData[2] = Lin_FrameData[23].poyload.byteData[2];

            Lin_FrameData[6].poyload.byteData[3] = Lin_FrameData[13].poyload.byteData[0];
            Lin_FrameData[6].poyload.byteData[4] = Lin_FrameData[13].poyload.byteData[1];
            Lin_FrameData[6].poyload.byteData[5] = Lin_FrameData[13].poyload.byteData[2];

            Lin_FrameData[7].poyload.byteData[0] = Lin_FrameData[14].poyload.byteData[0];
            Lin_FrameData[7].poyload.byteData[1] = Lin_FrameData[14].poyload.byteData[1];
            Lin_FrameData[7].poyload.byteData[2] = Lin_FrameData[14].poyload.byteData[2];

            if((s2Key != 0) && (s3Key != 0u) && (s2KeyPrev != s2Key) && (s3KeyPrev != s3Key))
            {
                LinNm_RequestSleep(true);

                s2KeyPrev = s2Key;
                s3KeyPrev = s3Key;
            }

            if((s4Key != 0) && (s3Key != 0u) && (s4KeyPrev != s4Key) && (s3KeyPrev != s3Key))
            {
                targetScheduleTblIdx = LINSCHCFG_TBL_IDX_SPORADIC_1;

                if(LinSchedule_ReqSwitchScheduleTbl(0, targetScheduleTblIdx) == true)
                {
                    switchScheduleReq = 0;
                }

                s4KeyPrev = s4Key;
                s3KeyPrev = s3Key;
            }

            if ((s4Key != 0) && (s2Key != 0u) && (s2KeyPrev != s2Key) && (s4KeyPrev != s4Key))
            {
                targetScheduleTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0;

                if(LinSchedule_ReqSwitchScheduleTbl(0, targetScheduleTblIdx) == true)
                {
                    switchScheduleReq = 0;
                }

                s2KeyPrev = s2Key;
                s4KeyPrev = s4Key;
            }

#else
#if LINCFG_CH0_USED == LINCFG_CH_ACTIVE

#if SLAVE_NODE_ID == 1u
            /* Event */
            Lin_FrameData[14].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[14].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[14].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[13].poyload.byteData[0]   = s2PressCnt;
            Lin_FrameData[13].poyload.byteData[1]   = s3PressCnt;
            Lin_FrameData[13].poyload.byteData[2]   = s4PressCnt;

            Lin_FrameData[9].poyload.byteData[0]   = s2PressCnt;
            Lin_FrameData[9].poyload.byteData[1]   = s3PressCnt;
            Lin_FrameData[9].poyload.byteData[2]   = s4PressCnt;

            /* Tx the received data from master */
            Lin_FrameData[8].poyload.byteData[0] = Lin_FrameData[0].poyload.byteData[0];
            Lin_FrameData[8].poyload.byteData[1] = Lin_FrameData[0].poyload.byteData[1];
            Lin_FrameData[8].poyload.byteData[2] = Lin_FrameData[0].poyload.byteData[2];

            if((s2Key != 0) && (s3Key != 0u) && (s2KeyPrev != s2Key) && (s3KeyPrev != s3Key))
            {
                LinNm_SetActiveRequestWakeUp();

                s2KeyPrev = s2Key;
                s3KeyPrev = s3Key;
            }

#elif SLAVE_NODE_ID == 2u
            /* Event */
            Lin_FrameData[22].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[22].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[22].poyload.byteData[2] = s4PressCnt;
            
            Lin_FrameData[23].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[23].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[23].poyload.byteData[2] = s4PressCnt;
            
            Lin_FrameData[17].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[17].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[17].poyload.byteData[2] = s4PressCnt;

            /* Tx the received data from master */
            Lin_FrameData[18].poyload.byteData[0]   = Lin_FrameData[1].poyload.byteData[0];
            Lin_FrameData[18].poyload.byteData[1] = Lin_FrameData[1].poyload.byteData[1];
            Lin_FrameData[18].poyload.byteData[2]   = Lin_FrameData[1].poyload.byteData[2];

#elif SLAVE_NODE_ID == 3u
            /* Event */
            Lin_FrameData[31].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[31].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[31].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[30].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[30].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[30].poyload.byteData[2] = s4PressCnt;

            Lin_FrameData[25].poyload.byteData[0] = s2PressCnt;
            Lin_FrameData[25].poyload.byteData[1] = s3PressCnt;
            Lin_FrameData[25].poyload.byteData[2] = s4PressCnt;

            /* Tx the received data from master */
            Lin_FrameData[26].poyload.byteData[0] = Lin_FrameData[3].poyload.byteData[0];
            Lin_FrameData[26].poyload.byteData[1] = Lin_FrameData[3].poyload.byteData[1];
            Lin_FrameData[26].poyload.byteData[2] = Lin_FrameData[3].poyload.byteData[2];
#else

#endif

#endif
#endif
        }
    }
}
