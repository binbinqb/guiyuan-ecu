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

/*! \brief LPTMR was used for external input pulse counting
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

uint32_t lptmrIrqCnt = 0;

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Lptmr_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The LPTMR interrupt handle function.
 * \param[in] none
 * \return none
 */
void LPTMR_Handler(void)
{
    if(true == LptmrDrv_IsCompareEventAcvt(&mcu.lptmrDrv))
    {
        LptmrDrv_ClearCompareFlag(&mcu.lptmrDrv);
        lptmrIrqCnt++;
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* LPTMR init */
    Lptmr_Init();

    while(1)
    {
        ;
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable SIRC DIV clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV, &clockConfig);

    /* enable LPTMR clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC_DIV;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPTMR, &clockConfig);

    /* enable PORTD clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
}

/*! \brief The lptmr config for the project.
 * \param[in] none
 * \return none
 */
static void Lptmr_Init(void)
{
    LptmrDrv_ConfigType lptmrConfig;

    /* Configures the pin muxing , PTD5 is configed as LPTMR0_ALT2*/
    PinsDrv_SetMuxModeSel(&mcu.ptd, 0x05, (PinsDrv_MuxType)0x03);

    /* get the defaule config value of LPTMR */
    LptmrDrv_GetDefaultConfig(&lptmrConfig);

    /* set the LPTMR config value */
    lptmrConfig.dmaRequest      = false;
    lptmrConfig.interruptEnable = true;
    lptmrConfig.freeRun         = false;
    lptmrConfig.workMode        = LPTMRDRV_WORKMODE_PULSECOUNTER;
    /* disable prescaler */
    lptmrConfig.bypassPrescaler = true;
    lptmrConfig.prescaler       = (LptmrDrv_PrescaleType)0x00;
    /* interrupt once every detected 1000 pulses */
    lptmrConfig.compareValue = 1000;
    lptmrConfig.pinSelect    = LPTMRDRV_PINSELECT_INPUT2;
    lptmrConfig.pinPolarity  = LPTMRDRV_PINPOLARITY_RISING;
    LptmrDrv_Configure(&mcu.lptmrDrv, &lptmrConfig);

    /* enable interrupt */
    IrqDrv_EnableIrq(LPTMR_IRQn);

    /* enable LPTMR */
    LptmrDrv_Enable(&mcu.lptmrDrv, true);
}
