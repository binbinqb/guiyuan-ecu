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

/*! \brief This example is a simple example of led flashing
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define LED_RED_PORT        (mcu.ptc)
#define LED_GRE_PORT        (mcu.ptc)
#define LED_BLU_PORT        (mcu.ptc)
#define LED_RED_PIN         (1u)
#define LED_GRE_PIN         (2u)
#define LED_BLU_PIN         (3u)
#define RGB_RED_PORT        (mcu.ptb)
#define RGB_GRE_PORT        (mcu.ptb)
#define RGB_BLU_PORT        (mcu.ptb)
#define RGB_RED_PIN         (2u)
#define RGB_GRE_PIN         (0u)
#define RGB_BLU_PIN         (1u)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

typedef enum
{
    INPUT = 0,
    OUTPUT
}PinDirType;

typedef enum
{
    LED_ON = 0,
    LED_OFF
}LedSwitchType;

typedef enum
{
    RGB_OFF = 0,
    RGB_ON
}RgbSwitchType;

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

static int64_t timer_1ms = 0;

/*******************************************************************************
 * the constants
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief systick interrupt handler
 * \param[in] none
 * return none
 */
void SysTick_Handler(void)
{
    timer_1ms ++;

}

/*! \brief get current time stamp
 * \param[in] none
 * return none
 */
int64_t GetCurTimeStamp(void)
{
    return timer_1ms;
}

/*! \brief Millisecond delay
 * \param[in] ms:The number of milliseconds to delay
 * return none
 */
static void MsDelay(uint32_t ms)
{
    uint32_t startTimeCnt = 0;
    uint32_t currentTimeCnt = 0;
    uint32_t timeCnt = 0;

    startTimeCnt = timer_1ms;

    while(1)
    {
        currentTimeCnt = timer_1ms;

        if(currentTimeCnt >= startTimeCnt)
        {
            timeCnt = currentTimeCnt - startTimeCnt;
        }
        else if(currentTimeCnt < startTimeCnt)
        {
            timeCnt = 0xFFFFFFFFUL - startTimeCnt + currentTimeCnt;
        }

        if(timeCnt > ms)
        {
            break;
        }
    }
}

/*! \brief The clock config function.
 * \param[in] none
 * \return none
 */
static void Clock_Config(void)
{
	uint32_t sysClkFreq = 0;
    ClockDrv_ModuleClkConfigType clockConfig;

    /* set systick work at 1ms period */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &sysClkFreq);
    SysTick_Config(sysClkFreq / 1000);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
}

/*! \brief Initialize LED related pins .
 * \param[in] none
 * \return none
 */
static void LedInit(void)
{
    /* PORT and pins as GPIO (LED D7 D8 D9 RGB) */
    /* LED D7 */
    PinsDrv_SetMuxModeSel(&LED_RED_PORT, LED_RED_PIN, PINSDRV_MUX_AS_GPIO);

    /* LED D8 */
    PinsDrv_SetMuxModeSel(&LED_GRE_PORT, LED_GRE_PIN, PINSDRV_MUX_AS_GPIO);

    /* LED D9 */
    PinsDrv_SetMuxModeSel(&LED_BLU_PORT, LED_BLU_PIN, PINSDRV_MUX_AS_GPIO);

    /* LED_RGB RED */
    PinsDrv_SetMuxModeSel(&RGB_RED_PORT, RGB_RED_PIN, PINSDRV_MUX_AS_GPIO);

    /* LED_RGB GREEN */
    PinsDrv_SetMuxModeSel(&RGB_GRE_PORT, RGB_GRE_PIN, PINSDRV_MUX_AS_GPIO);

    /* LED_RGB BLUE */
    PinsDrv_SetMuxModeSel(&RGB_BLU_PORT, RGB_BLU_PIN, PINSDRV_MUX_AS_GPIO);

    /* set PORT and pins direction is output */
    PinsDrv_SetPinDirection(&LED_RED_PORT, LED_RED_PIN, OUTPUT);
    PinsDrv_SetPinDirection(&LED_GRE_PORT, LED_GRE_PIN, OUTPUT);
    PinsDrv_SetPinDirection(&LED_BLU_PORT, LED_BLU_PIN, OUTPUT);

    PinsDrv_SetPinDirection(&RGB_RED_PORT, RGB_RED_PIN, OUTPUT);
    PinsDrv_SetPinDirection(&RGB_GRE_PORT, RGB_GRE_PIN, OUTPUT);
    PinsDrv_SetPinDirection(&RGB_BLU_PORT, RGB_BLU_PIN, OUTPUT);
}

/*! \brief LED Run .
 * \param[in] none
 * \return none
 */
void LedRun(void)
{
    PinsDrv_WritePin(&LED_RED_PORT, LED_RED_PIN, LED_OFF);
    PinsDrv_WritePin(&LED_GRE_PORT, LED_GRE_PIN, LED_OFF);
    PinsDrv_WritePin(&LED_BLU_PORT, LED_BLU_PIN, LED_OFF);
    PinsDrv_WritePin(&RGB_RED_PORT, RGB_RED_PIN, RGB_OFF);
    PinsDrv_WritePin(&RGB_GRE_PORT, RGB_GRE_PIN, RGB_OFF);
    PinsDrv_WritePin(&RGB_BLU_PORT, RGB_BLU_PIN, RGB_OFF);

    PinsDrv_WritePin(&RGB_BLU_PORT, RGB_BLU_PIN, RGB_OFF);
    PinsDrv_WritePin(&LED_GRE_PORT, LED_GRE_PIN, LED_ON);
    MsDelay(500);
    PinsDrv_WritePin(&LED_GRE_PORT, LED_GRE_PIN, LED_OFF);
    PinsDrv_WritePin(&LED_RED_PORT, LED_RED_PIN, LED_ON);
    MsDelay(500);
    PinsDrv_WritePin(&LED_RED_PORT, LED_RED_PIN, LED_OFF);
    PinsDrv_WritePin(&LED_BLU_PORT, LED_BLU_PIN, LED_ON);
    MsDelay(500);
    PinsDrv_WritePin(&LED_BLU_PORT, LED_BLU_PIN, LED_OFF);
    PinsDrv_WritePin(&RGB_RED_PORT, RGB_RED_PIN, RGB_ON);
    MsDelay(500);
    PinsDrv_WritePin(&RGB_RED_PORT, RGB_RED_PIN, RGB_OFF);
    PinsDrv_WritePin(&RGB_GRE_PORT, RGB_GRE_PIN, RGB_ON);
    MsDelay(500);
    PinsDrv_WritePin(&RGB_GRE_PORT, RGB_GRE_PIN, RGB_OFF);
    PinsDrv_WritePin(&RGB_BLU_PORT, RGB_BLU_PIN, RGB_ON);
    MsDelay(500);
}

int main(void)
{
    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Config();

    /* LED init */
    LedInit();

    while(1)
    {
        LedRun();
    }
}
