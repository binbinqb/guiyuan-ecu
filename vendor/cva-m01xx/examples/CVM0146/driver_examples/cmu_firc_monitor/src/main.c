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

/*! \brief Monitors the FIRC clock and generates an interrupt if it exceeds
 *         the allowable error range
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

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Cmu_Firc_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The CMU FIRC interrupt handle function.
 * \param[in] none
 * \return none
 */
void CMU_Firc_Handler(void)
{
    if(CmuDrv_IsFreqHighEventAcvt(&mcu.cmuFirc) || CmuDrv_IsFreqLowEventAcvt(&mcu.cmuFirc))
    {
        /* disable CMUF and clear high / low flag to suppress event */
        CmuDrv_EnableFreqCheck(&mcu.cmuFirc, false);
        CmuDrv_ClearFreqHighEventFlag(&mcu.cmuFirc);
        CmuDrv_ClearFreqLowEventFlag(&mcu.cmuFirc);
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    /* set priority group, 2 bits for pre-emption priority, 2 bits for subpriority */
    IrqDrv_SetPriorityGrouping(0x05);

    /* MCU init */
    Mcu_Init(&mcu);

    /* CMU firc init */
    Cmu_Firc_Init();

    while(1)
    {
        ;
    }
}

/*! \brief The CMU FIRC config for the project.
 * \param[in] none
 * \return none
 */
static void Cmu_Firc_Init(void)
{
    uint32_t                     sircClkFreq = 0;
    uint32_t                     fircClkFreq = 0;
    uint32_t                     tryCnt = 0;
    ClockDrv_ModuleClkConfigType clockConfig;
    CmuDrv_ConfigType            cmufConfig;

    tryCnt = 0;
    /* get SIRC clock frequency */
    while((false == ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SIRC, &sircClkFreq)) && (tryCnt < 10))
    {
        /* get SIRC clock frequency failed, try reconfig SIRC */
        clockConfig.gating = true;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC, &clockConfig);
        tryCnt++;
    }

    /* get SIRC clock frequency failed 10 timers, return*/
    if(tryCnt >= 10)
    {
        return;
    }

    /* polyspace-begin DEFECT:USELESS_IF [No action planned:Medium] "Still reserve though it's maybe unreachable" */
    tryCnt = 0;
    /* get FIRC clock frequency */
    while((false == ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_FIRC, &fircClkFreq)) && (tryCnt < 10))
    {
        /* get FIRC clock frequency failed, try reconfig SIRC */
        clockConfig.gating = true;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_FIRC, &clockConfig);
        tryCnt++;
    }

    /* get FIRC clock frequency failed 10 timers, return*/
    if(tryCnt >= 10)
    {
        return;
    }

    /* enable CMU FIRC clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMUF, &clockConfig);

    /* get the default config value of CMUP */
    CmuDrv_GetDefaultConfig(&cmufConfig);

    /* set reference clock counter, The ideal number of detection clocks: Monitor_Clk / Ref_Clk * REF_CNT */
    cmufConfig.refClkCnt = 5000u;
    /* set monitor clock max counter, deviation +5%, CMU Internal consumption 6 monitor clk */
    cmufConfig.highRefFreq = (uint32_t)((double)fircClkFreq / sircClkFreq * 5000 * 1.05 + 6);
    /* set monitor clock min counter, deviation -5%, CMU Internal consumption 6 monitor clk */
    cmufConfig.lowRefFreq = (uint32_t)((double)fircClkFreq / sircClkFreq * 5000 * 0.95 - 6);
    /* enable frequency too high and too low interrupt, disable reset */
    cmufConfig.highFreqEventSt = CMUDRV_ENABLE_INT_DISABLE_RST;
    cmufConfig.lowFreqEventSt  = CMUDRV_ENABLE_INT_DISABLE_RST;
    CmuDrv_Configure(&mcu.cmuFirc, &cmufConfig);

    if((cmufConfig.highFreqEventSt == CMUDRV_ENABLE_INT_DISABLE_RST) || (cmufConfig.lowFreqEventSt == CMUDRV_ENABLE_INT_DISABLE_RST))
    {
        /* set preempt priority and sub priority */
        IrqDrv_SetPriority(CMU_Firc_IRQn, 2, 2);
        /* enable interrupt */
        NVIC_EnableIRQ(CMU_Firc_IRQn);
    }

    /* enable CMU FIRC */
    CmuDrv_EnableFreqCheck(&mcu.cmuFirc, true);
    /* polyspace-end DEFECT:USELESS_IF [No action planned:Medium] "Still reserve though it's maybe unreachable" */
}
