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
 
/*! \brief: Error injection check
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

EimDrv_ChnCfgType g_userConfig = {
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

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Eim_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/* SVC Exception interrupt */
void SVC_Handler(void)
{
    /* Switch to supervisor mode need to be done through an exception handler*/
    CpuDrv_ChangeToSupervisorMode();
}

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

    /* Mpu init */
    Eim_Init();

    while(1)
    {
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
}

/*! \brief The mpu config for the project.
 * \param[in] none
 * \return none
 */
static void Eim_Init(void)
{
    EimDrv_ChnCfgType defaultConfig = {0};

    /* get register default value */
    EimDrv_GetDefaultConfig(&defaultConfig);

    /* set user config parameters */
    defaultConfig = g_userConfig;

    /* Eim global enable set */
    EimDrv_EnableGlobalChn(&mcu.eimDrv, defaultConfig.globalEnable);
    /* Eim used channel enable set */
    EimDrv_EnableChannel(&mcu.eimDrv, EIMDRV_ERRIN_ENABLE_CH1, defaultConfig.chnNumStatus[EIMDRV_ERRIN_ENABLE_CH1]);
    /* Eim error ejection set */
    EimDrv_SetSramErrInStatus(&mcu.eimDrv, &defaultConfig.accSramCfg[EIMDRV_ERRIN_SRAMU], EIMDRV_ERRIN_SRAMU);
}

