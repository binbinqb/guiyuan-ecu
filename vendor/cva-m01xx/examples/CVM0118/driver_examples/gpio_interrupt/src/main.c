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

/*! \brief Gpio example -- press & release the user buttons to turn on & off the LEDs.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define LED_RED                ( 3  )
#define LED_GREEN              ( 5  )
#define LED_BLUE               ( 11 )

#define BUTTON_S2              ( 0 )
#define BUTTON_S3              ( 1 )
#define BUTTON_S4              ( 2 )

#define GPIO_INPUT             ( 0 )
#define GPIO_OUTPUT            ( 1 )

#define LED_ON                 ( 0 )
#define LED_OFF                ( 1 )

/*******************************************************************************
 * the typedefs
 ******************************************************************************/


/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;

static uint32_t timer_1ms = 0;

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

/*! \brief port interrupt handler
 * \param[in] none
 * return none
 */
void PORT_Handler(void)
{
    if((PinsDrv_GetPortIntFlag(&mcu.ptd) >> BUTTON_S2) & 0x1)
    {
        PinsDrv_ClearPinIntFlagCmd(&mcu.ptd, BUTTON_S2);
        /* toggle the blue led */
        PinsDrv_TogglePin(&mcu.pta, LED_BLUE);
    }

    if((PinsDrv_GetPortIntFlag(&mcu.ptd) >> BUTTON_S3) & 0x1)
    {
        PinsDrv_ClearPinIntFlagCmd(&mcu.ptd, BUTTON_S3);
        /* toggle the green led */
        PinsDrv_TogglePin(&mcu.ptd, LED_GREEN);
    }

    if((PinsDrv_GetPortIntFlag(&mcu.ptd) >> BUTTON_S4) & 0x1)
    {
        PinsDrv_ClearPinIntFlagCmd(&mcu.ptd, BUTTON_S4);
        /* toggle the red led */
        PinsDrv_TogglePin(&mcu.ptd, LED_RED);
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    uint32_t sysClkFreq = 0;
    ClockDrv_ModuleClkConfigType clockConfig;

    /* set systick work at 1ms period */
    while(!ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &sysClkFreq));
    SysTick_Config(sysClkFreq / 1000);

    /* enable PORT clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    clockConfig.source = CLOCKDRV_APB;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD_FLT, &clockConfig);
}

/*! \brief Initialize LED related pins .
 * \param[in] none
 * \return none
 */
static void LedInit(void)
{
    /* LED RED */
    PinsDrv_SetMuxModeSel(&mcu.ptd, LED_RED, PINSDRV_MUX_AS_GPIO);

    /* LED GREEN */
    PinsDrv_SetMuxModeSel(&mcu.ptd, LED_GREEN, PINSDRV_MUX_AS_GPIO);

    /* LED BLUE */
    PinsDrv_SetMuxModeSel(&mcu.pta, LED_BLUE, PINSDRV_MUX_AS_GPIO);

    /* set direction */
    PinsDrv_SetPinDirection(&mcu.ptd, LED_RED,   GPIO_OUTPUT);
    PinsDrv_SetPinDirection(&mcu.ptd, LED_GREEN, GPIO_OUTPUT);
    PinsDrv_SetPinDirection(&mcu.pta, LED_BLUE,  GPIO_OUTPUT);

    /* init led */
    PinsDrv_WritePin(&mcu.ptd, LED_RED,   LED_OFF);
    PinsDrv_WritePin(&mcu.ptd, LED_GREEN, LED_OFF);
    PinsDrv_WritePin(&mcu.pta, LED_BLUE,  LED_OFF);
}

/*! \brief Initialize button related pins .
 * \param[in] none
 * \return none
 */
static void ButtonInit(void)
{
    PinsDrv_FilterConfigType filterConfig;

    /* GPIO_BUTTON_S2 */
    PinsDrv_SetMuxModeSel(&mcu.ptd, BUTTON_S2, PINSDRV_MUX_AS_GPIO);

    /* GPIO_BUTTON_S3 */
    PinsDrv_SetMuxModeSel(&mcu.ptd, BUTTON_S3, PINSDRV_MUX_AS_GPIO);

    /* GPIO_BUTTON_S4 */
    PinsDrv_SetMuxModeSel(&mcu.ptd, BUTTON_S4, PINSDRV_MUX_AS_GPIO);

    /* config digital filter */
    filterConfig.width = 0x1F;
    PinsDrv_ConfigDigitalFilter(&mcu.ptd, &filterConfig);
    /* enable digital filter */
    PinsDrv_EnableDigitalFilter(&mcu.ptd, BUTTON_S2);
    PinsDrv_EnableDigitalFilter(&mcu.ptd, BUTTON_S3);
    PinsDrv_EnableDigitalFilter(&mcu.ptd, BUTTON_S4);

    /* set direction */
    PinsDrv_SetPinDirection(&mcu.ptd, BUTTON_S2, GPIO_INPUT);
    PinsDrv_SetPinDirection(&mcu.ptd, BUTTON_S3, GPIO_INPUT);
    PinsDrv_SetPinDirection(&mcu.ptd, BUTTON_S4, GPIO_INPUT);

    /* config interrupt */
    PinsDrv_SetPinIntSel(&mcu.ptd, BUTTON_S2, PINSDRV_INT_EITHER_EDGE);
    PinsDrv_SetPinIntSel(&mcu.ptd, BUTTON_S3, PINSDRV_INT_EITHER_EDGE);
    PinsDrv_SetPinIntSel(&mcu.ptd, BUTTON_S4, PINSDRV_INT_EITHER_EDGE);

    /* enable irq */
    NVIC_EnableIRQ(PORT_IRQn);
}

int main(void)
{
    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* LED init */
    LedInit();

    /* BUTTON init */
    ButtonInit();

    /* forever loop */
    for(;;)
    {
        ;
    }
}
