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

/*! \brief Monitors the PLL clock and generates an interrupt if it exceeds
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

static void Cmu_Pll_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The CMU PLL interrupt handle function.
 * \param[in] none
 * \return none
 */
void CMU_Pll_Handler(void)
{
    if(CmuDrv_IsFreqHighEventAcvt(&mcu.cmuPll) || CmuDrv_IsFreqLowEventAcvt(&mcu.cmuPll))
    {
        /* disable CMUP and clear high / low flag to suppress event */
        CmuDrv_EnableFreqCheck(&mcu.cmuPll, false);
        CmuDrv_ClearFreqHighEventFlag(&mcu.cmuPll);
        CmuDrv_ClearFreqLowEventFlag(&mcu.cmuPll);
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

    /* CMU PLL init */
    Cmu_Pll_Init();

    while(1)
    {
        ;
    }
}

/*! \brief The CMU PLL config for the project.
 * \param[in] none
 * \return none
 */
static void Cmu_Pll_Init(void)
{
    uint32_t                     sircClkFreq = 0;
    uint32_t                     pllClkFreq = 0;
    uint32_t                     tryCnt = 0;
    ClockDrv_ModuleClkConfigType clockConfig;
    CmuDrv_ConfigType            cmupConfig;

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
    /* get PLL clock frequency */
    while((false == ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_PLL, &pllClkFreq)) && (tryCnt < 10))
    {
        /* get PLL clock frequency failed, try reconfig PLL */
        clockConfig.source = CLOCKDRV_FIRC;
        clockConfig.pllConfig.fblSel = 1;
        clockConfig.pllConfig.postDiv = 3;
        clockConfig.pllConfig.preDiv = 1;
        clockConfig.mult = 15;
        clockConfig.gating = true;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL, &clockConfig);
        tryCnt++;
    }

    /* get PLL clock frequency failed 10 timers, return*/
    if(tryCnt >= 10)
    {
        return;
    }

    /* enable CMU PLL clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CMUP, &clockConfig);

    /* get the default config value of CMUP */
    CmuDrv_GetDefaultConfig(&cmupConfig);

    /* set reference clock counter, The ideal number of detection clocks: Monitor_Clk / Ref_Clk * REF_CNT */
    cmupConfig.refClkCnt = 5000u;
    /* set monitor clock max counter, deviation +5%, CMU Internal consumption 6 monitor clk */
    cmupConfig.highRefFreq = (uint32_t)((double)pllClkFreq / sircClkFreq * 5000 * 1.05 + 6);
    /* set monitor clock min counter, deviation -5%, CMU Internal consumption 6 monitor clk */
    cmupConfig.lowRefFreq = (uint32_t)((double)pllClkFreq / sircClkFreq * 5000 * 0.95 - 6);
    /* enable frequency too high and too low interrupt, disable reset */
    cmupConfig.highFreqEventSt = CMUDRV_ENABLE_INT_DISABLE_RST;
    cmupConfig.lowFreqEventSt  = CMUDRV_ENABLE_INT_DISABLE_RST;
    CmuDrv_Configure(&mcu.cmuPll, &cmupConfig);

    if((cmupConfig.highFreqEventSt == CMUDRV_ENABLE_INT_DISABLE_RST) || (cmupConfig.lowFreqEventSt == CMUDRV_ENABLE_INT_DISABLE_RST))
    {
        /* set preempt priority and sub priority */
        IrqDrv_SetPriority(CMU_Pll_IRQn, 2, 2);
        /* enable interrupt */
        NVIC_EnableIRQ(CMU_Pll_IRQn);
    }

    /* enable CMU PLL */
    CmuDrv_EnableFreqCheck(&mcu.cmuPll, true);
    /* polyspace-end DEFECT:USELESS_IF [No action planned:Medium] "Still reserve though it's maybe unreachable" */
}
