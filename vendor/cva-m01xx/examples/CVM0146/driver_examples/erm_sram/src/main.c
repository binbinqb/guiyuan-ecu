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

/*! \brief: Error injection from EIM to ERM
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

EimDrv_ChnCfgType g_userEimConfig = {
    .globalEnable = true,
    /* EIMDRV_ERRIN_SRAMU channel select */
    .chnNumStatus[EIMDRV_ERRIN_SRAMU] = true,  
    .accSramCfg[EIMDRV_ERRIN_SRAMU] = {
        .chk = 0,
        /* data error ejection */
        .data = 0x1,       
        .addr = 0x0,
    },
};

ErmDrv_ChnErrConfigType g_userErmConfig = {
    .chnEvent[ERMDRV_CH1_RECOVER_IRQ] = true,
    .chnEvent[ERMDRV_CH1_NONRECOVER_IRQ] = true,
    .chnIrq[ERMDRV_CH1_RECOVER_IRQ] = true,
    .chnIrq[ERMDRV_CH1_NONRECOVER_IRQ] = true, 
};

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Eim_Init(void);
static void Erm_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    /* set priority group */
    IrqDrv_SetPriorityGrouping(0x05);

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* Eim init */
    Eim_Init();

    /* Erm init */
    Erm_Init();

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

    /* enable EIM config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_EIM, &clockConfig);
    
    /* enable ERM config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ERM, &clockConfig);
    
}

/*! \brief The Eim config for the project.
 * \param[in] none
 * \return none
 */
static void Eim_Init(void)
{
    EimDrv_ChnCfgType defaultConfig = {0};

    /* get register default value */
    EimDrv_GetDefaultConfig(&defaultConfig);

    /* set user config parameters */
    defaultConfig = g_userEimConfig;

    /* Eim global enable set */
    EimDrv_EnableGlobalChn(&mcu.eimDrv, defaultConfig.globalEnable);
    /* Eim used channel enable set */
    EimDrv_EnableChannel(&mcu.eimDrv, EIMDRV_ERRIN_ENABLE_CH1, defaultConfig.chnNumStatus[EIMDRV_ERRIN_ENABLE_CH1]);
    /* Eim error ejection set */
    EimDrv_SetSramErrInStatus(&mcu.eimDrv, &defaultConfig.accSramCfg[EIMDRV_ERRIN_SRAMU], EIMDRV_ERRIN_SRAMU);
}

/*! \brief The Erm config for the project.
 * \param[in] none
 * \return none
 */
static void Erm_Init(void)
{
    ErmDrv_ChnErrConfigType defaultConfig;

    /* get ERM default config */
    ErmDrv_GetDefaultConfig(&defaultConfig);

    defaultConfig = g_userErmConfig;

    /* set SRAMU interrupt single bit enable */
    ErmDrv_SetChnErrIrqEnable(&mcu.ermDrv, ERMDRV_CH1_RECOVER_IRQ, defaultConfig.chnEvent[ERMDRV_CH1_RECOVER_IRQ]);
}

