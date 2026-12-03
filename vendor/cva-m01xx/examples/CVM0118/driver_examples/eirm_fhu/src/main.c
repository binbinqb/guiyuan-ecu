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

/*! \brief This example is to show how to use the EIM ERM FHU module to generate 
 *  error injection, report and reaction.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum {
    EIM_INJECT_SINGLE_BIT,
    EIM_INJECT_MULTI_BIT,
    EIM_INJECT_NONE
} EimErrInject;

typedef enum {
    FHUDRV_IRQ,
    FHUDRV_RST,
    FHUDRV_NMI
}fhuFltRctMode;

/*******************************************************************************
 * the globals
 ******************************************************************************/

/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/
void eim_init(EimErrInject errBitCnt);

void SVC_Handler(void)
{
    /* Switch to supervisor mode need to be done through an exception handler*/
    CpuDrv_ChangeToSupervisorMode();
}

void FHU_Handler(void)
{
    /* disable fault innjection */
    eim_init(EIM_INJECT_NONE);

    /* clear FHU fault record status */
    FhuDrv_ClearChnSts(&mcu.fhuDrv, FHUDRV_CHNID_SRAM_SEC);
}

void clock_init(void)
{
    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable EIM config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_EIM, &clockConfig);

    /* enable ERM config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ERM, &clockConfig);

    /* enable FHU config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_FHU, &clockConfig);
}

void eim_init(EimErrInject errBitCnt)
{
    EimDrv_ChnCfgType eimCfg;

    /* get EIM default config */
    EimDrv_GetDefaultConfig(&eimCfg);

    if (errBitCnt == EIM_INJECT_SINGLE_BIT)
    {
        eimCfg.accSramCfg.data_l = 0x01;
    }
    else if (errBitCnt == EIM_INJECT_MULTI_BIT)
    {
        eimCfg.accSramCfg.data_l = 0x03;
    }
    else
    {
        eimCfg.accSramCfg.data_l = 0x00;
    }

    /* EIM SRAM error injection */
    EimDrv_SetSramErrInStatus(&mcu.eimDrv, &eimCfg.accSramCfg);
    /* EIM global channel enable */
    EimDrv_EnableGlobalChn(&mcu.eimDrv, true);
    /* EIM SRAM injection channel enable */
    EimDrv_EnableChannel(&mcu.eimDrv, true);
}

void erm_init(ErmDrv_ChnNumType ermChnTypeEn)
{
    /* ERM error report channel enable */
    ErmDrv_SetChnErrIrqEnable(&mcu.ermDrv, ermChnTypeEn, true);
}

void fhu_init(FhuDrv_ChnIdType chn, fhuFltRctMode fltRctMode)
{
    FhuDrv_ConfigType fhuCfg;

    /* clear fhuCfg */
    memset(&fhuCfg, 0, sizeof(FhuDrv_ConfigType));

    /* enable FHU channel */
    fhuCfg.chnEn = 1 << chn;
    /* set the fault reaction mode */
    if(fltRctMode == FHUDRV_IRQ)
    {
        /* set fault reaction as interrupt */
        fhuCfg.irqEn = 1 << chn;
    }
    else if(fltRctMode == FHUDRV_RST)
    {
        /* set fault reaction as reset */
        fhuCfg.rstEn = 1 << chn;
    }
    else if(fltRctMode == FHUDRV_NMI)
    {
        /* set fault reaction as NMI */
        fhuCfg.nmiEn = 1 << chn;
    }
    else
    {
        /* set fault reaction as none */
    }
    /* init FHU */
    FhuDrv_Config(&mcu.fhuDrv, &fhuCfg);
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* peripheral init */
    clock_init();

    /* CPU enter supervisior mode */
    CpuDrv_EnterSupervisorMode();

    /* enable FHU interrupt */
    IrqDrv_EnableIrq(FHU_IRQn);

    /* FHU init config */
    fhu_init(FHUDRV_CHNID_SRAM_SEC, FHUDRV_IRQ);

    /* ERM init config */
    erm_init(ERMDRV_CH0_RECOVER_SRAM_IRQ);

    /* EIM init config */
    eim_init(EIM_INJECT_SINGLE_BIT);

    /* forever loop */
    for(;;)
    {

    }
}
