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
 
/*! \brief: Error injection to FCCU and EOut output PWM
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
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
    .accSramCfg[EIMDRV_ERRIN_SRAMU]   = {
        .chk  = (0 << 0),
        /* data error injection */
        .data = (1 << 0),
        .addr = (0 << 31),

    },
};

ErmDrv_ChnErrConfigType g_userErmConfig = {
    .chnEvent[ERMDRV_CH1_RECOVER_IRQ]       = true,
    .chnEvent[ERMDRV_CH1_NONRECOVER_IRQ]    = true,
    .chnIrq[ERMDRV_CH1_RECOVER_IRQ]         = true,
    .chnIrq[ERMDRV_CH1_NONRECOVER_IRQ]      = true,
};

FccuDrv_ChnCtrlType g_userFccuCtrlConfig = {
    .chnRstEn       = 0 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
    .chnAlarmIrqEn  = 0 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
    .chnNmiEn       = 0 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
    .chnEOutEn      = 0 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
    .chnErrInEn     = 1 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
    .chnErrTypeSet  = 1 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC,
};

FccuDrv_EOutCtrlType g_userFccuEOutConfig = {
    /* EOut PWM freq 1KHz */
    .eoutPwmFreq        = 0xC2F0,
    /* OSC: 48KHz 5MS */
    .eoutMinHoldTime    = 0x3A980,
    /* EOut Polarity level */
    .eoutPsStatus       = FCCUDRV_EOUT_PS_POL_HIGH,
    /* EOut enable */
    .eoutPadEnable      = FCCUDRV_EOUT_PAD_ENABLE
};

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Eim_Init(void);
static void Erm_Init(void);
static void Fccu_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/* SVC Exception interrupt */
void SVC_Handler(void)
{
    /* Switch to supervisor mode need to be done through an exception handler*/
    CpuDrv_ChangeToSupervisorMode();
}

/* FCCU Exception interrupt */
void FCCU_Handler(void)
{
    /* Disable SRAMU error inject */
    g_userEimConfig.accSramCfg[EIMDRV_ERRIN_SRAMU].data = 0;
    EimDrv_SetSramErrInStatus(&mcu.eimDrv, &g_userEimConfig.accSramCfg[EIMDRV_ERRIN_SRAMU], EIMDRV_ERRIN_SRAMU);

    /* Clear ERM Status reg */
    ErmDrv_ClrChnErrInfoStatus(&mcu.ermDrv, ERMDRV_CH1_RECOVER_IRQ);

    /* FCCU clear error status */
    FccuDrv_SetChnErrorStatusClear(&mcu.fccuDrv, 1 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC);

    /* FCCU Clear debug record status */
    FccuDrv_SetOpCtrl(&mcu.fccuDrv, FCCUDRV_SEL_CTRL_OP13);

    /* Clear Irq flag */
     FccuDrv_AlarmIrqStatusClr(&mcu.fccuDrv);
}

void NMI_Handler(void)
{
    /* Disable SRAMU error inject */
    g_userEimConfig.accSramCfg[EIMDRV_ERRIN_SRAMU].data = 0;
    EimDrv_SetSramErrInStatus(&mcu.eimDrv, &g_userEimConfig.accSramCfg[EIMDRV_ERRIN_SRAMU], EIMDRV_ERRIN_SRAMU);

    /* Clear ERM Status reg */
    ErmDrv_ClrChnErrInfoStatus(&mcu.ermDrv, ERMDRV_CH1_RECOVER_IRQ);

    /* FCCU clear error status */
    FccuDrv_SetChnErrorStatusClear(&mcu.fccuDrv, 1 << FCCUDRV_ERR_CH9_FLT_SRAMU_SBC);

    /* FCCU Clear debug record status */
    FccuDrv_SetOpCtrl(&mcu.fccuDrv, FCCUDRV_SEL_CTRL_OP13);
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

    /* Fccu init */
    Fccu_Init();

    /* Erm init */
    Erm_Init();
    /* Eim init */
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
    ClockDrv_ModuleClkConfigType clockConfig = {0};

    /* enable EIM config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_EIM, &clockConfig);
    
    /* enable ERM config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ERM, &clockConfig);

    /* enable FCCU config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_FCCU, &clockConfig);

    /* enable PORTA config clock (APB) */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);

    /* enable PORTA digital filter clock (APB) */
    clockConfig.gating = false;  /* 0 - APB, 1 - clkLpo128 clock */
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA_FLT, &clockConfig);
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
    memcpy(&defaultConfig, &g_userEimConfig, sizeof(EimDrv_ChnCfgType));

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

    CpuDrv_EnterSupervisorMode();

    /* get ERM default config */
    ErmDrv_GetDefaultConfig(&defaultConfig);

    defaultConfig = g_userErmConfig;

    /* set SRAMU interrupt single bit enable */
    ErmDrv_SetChnErrIrqEnable(&mcu.ermDrv, ERMDRV_CH1_RECOVER_IRQ, defaultConfig.chnEvent[ERMDRV_CH1_RECOVER_IRQ]);
}

/*! \brief The Fccu config for the project.
 * \param[in] none
 * \return none
 */
static void Fccu_Init(void)
{   
    /* EOut PORTA12 Enable */
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_ALT7);

    /* Enable FCCU Irq */
    NVIC_EnableIRQ(FCCU_IRQn);

    /* EOut config */
    FccuDrv_SetDebugMode(&mcu.fccuDrv, true);
    /* set config mode timeout interrupt enbale */
    FccuDrv_SetConfigTimeoutIrqMode(&mcu.fccuDrv, true);
    /* set error injection channel config */
    FccuDrv_SetChnConfig(&mcu.fccuDrv, &g_userFccuCtrlConfig);
    /* set error injection config, none software injection（EIM injection） */
    FccuDrv_SetChnFakeIn(&mcu.fccuDrv, 0);
    /* set EOut config */
    FccuDrv_SetEOutConfig(&mcu.fccuDrv, &g_userFccuEOutConfig);
}

