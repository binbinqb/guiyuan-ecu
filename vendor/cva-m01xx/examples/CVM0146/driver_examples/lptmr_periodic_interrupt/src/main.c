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

/*! \brief Use LPTMR to generate a periodic interrupt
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

static uint32_t s_intCnt = 0x00;

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Lptmr_Init(void);
static void Led_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The LPTMR interrupt handle function.
 * \param[in] none
 * \return none
 */
void LPTMR0_Handler(void)
{
    if(true == LptmrDrv_IsCompareEventAcvt(&mcu.lptmrDrv))
    {
        LptmrDrv_ClearCompareFlag(&mcu.lptmrDrv);
        if(++s_intCnt >= 1000)
        {
            s_intCnt = 0x00;
            PinsDrv_TogglePin(&mcu.ptd, 1);
        }
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable SIRC DIV2 clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV2, &clockConfig);

    /* enable LPTMR clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC_DIV2;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPTMR, &clockConfig);

    /* enable PORTD clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
}

/*! \brief The lptmr config for the project,the PTD1 pin level will toggle every 1khz.
 * \param[in] none
 * \return none
 */
static void Lptmr_Init(void)
{
    LptmrDrv_ConfigType lptmrConfig;

    /* get the defaule config value of LPTMR */
    LptmrDrv_GetDefaultConfig(&lptmrConfig);

    /* set the LPTMR config value */
    lptmrConfig.dmaRequest      = false;
    lptmrConfig.interruptEnable = true;
    lptmrConfig.freeRun         = false;
    lptmrConfig.workMode        = LPTMRDRV_WORKMODE_TIMER;
    /* disable prescaler */
    lptmrConfig.bypassPrescaler = true;
    lptmrConfig.prescaler       = (LptmrDrv_PrescaleType)0x00;
    /* lptmr clock: 8M, 1ms(1KHz) timer interrupt compare value:
     * clock_freq / ((bypassPrescaler == true) ? 1 : (1 << prescaler)) / int_freq - 1 */
    lptmrConfig.compareValue = 8000000 / 1 / 1000 - 1;
    LptmrDrv_Configure(&mcu.lptmrDrv, &lptmrConfig);

    /* set preempt priority and sub priority */
    IrqDrv_SetPriority(LPTMR0_IRQn, 3, 3);

    /* enable interrupt */
    IrqDrv_EnableIrq(LPTMR0_IRQn);

    /* enable LPTMR */
    LptmrDrv_Enable(&mcu.lptmrDrv, true);
}

static void Led_Init(void)
{
    /* PTD1 : led output pin */
    PinsDrv_SetMuxModeSel(&mcu.ptd, 1, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptd, 1, 1);
}

/*! \brief The main function for the project.
 * The LPTMR will interrupt at 1khz frequency and red led will toggle every 1 second .
 * \param[in] none
 * \return none
 */
int main(void)
{
    /* set priority group */
    IrqDrv_SetPriorityGrouping(0x05);

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* Indicator led init */
    Led_Init();

    /* LPTMR init */
    Lptmr_Init();

    while(1)
    {
        ;
    }
}
