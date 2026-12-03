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

/*! \brief master access sram_u protected by mpu
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define DEFAULT_CHECK_VAL (0xAAAAAAAAUL)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

volatile uint8_t testVar = 0;

volatile uint32_t g_varSramuRwx __attribute__((section(".SRAMU_VARIABLE_RWX_RWX")))   = DEFAULT_CHECK_VAL;
volatile uint32_t g_varSramuNone __attribute__((section(".SRAMU_VARIABLE_RWX_NONE"))) = DEFAULT_CHECK_VAL;
volatile uint32_t g_varSramuR __attribute__((section(".SRAMU_VARIABLE_RWX_R")))       = DEFAULT_CHECK_VAL;
volatile uint32_t g_varSramuW __attribute__((section(".SRAMU_VARIABLE_RWX_W")))       = DEFAULT_CHECK_VAL;
volatile uint32_t g_varSramuX __attribute__((section(".SRAMU_VARIABLE_RWX_X")))       = DEFAULT_CHECK_VAL;

__attribute__((section(".SRAMU_FUNC_RWX_RWX"))) void funcSramuRwxExcute(void)
{
    testVar++;
}

__attribute__((section(".SRAMU_FUNC_RWX_NONE"))) void funcSramuNoneExcute(void)
{
    testVar++;
}

__attribute__((section(".SRAMU_FUNC_RWX_R"))) void funcSramuRExcute(void)
{
    testVar++;
}

__attribute__((section(".SRAMU_FUNC_RWX_W"))) void funcSramuWExcute(void)
{
    testVar++;
}

/* master only have excute right */
__attribute__((section(".SRAMU_FUNC_RWX_X"))) void funcSramuXExcute(void)
{
    testVar++;
}

uint32_t g_hardFaultCnt = 0;

MpuDrv_ConfigType g_userConfig = {
  /* RGD1 Config, CPU access Sramu right RWX */
    .regDescCfgInfo[MPUDRV_CH1] = {
                                   .startAddr                         = 0x20008000UL,
                                   .endAddr                           = 0x2000803FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

    .regDescCfgInfo[MPUDRV_CH2] = {
                                   .startAddr                         = 0x20008200UL,
                                   .endAddr                           = 0x2000823FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD2 Config, CPU access Sramu right NONE */
    .regDescCfgInfo[MPUDRV_CH3] = {
                                   .startAddr                         = 0x20008040UL,
                                   .endAddr                           = 0x2000807FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

    .regDescCfgInfo[MPUDRV_CH4] = {
                                   .startAddr                         = 0x20008240UL,
                                   .endAddr                           = 0x2000827FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD3 Config, CPU access Sramu right Read */
    .regDescCfgInfo[MPUDRV_CH5] = {
                                   .startAddr                         = 0x20008080UL,
                                   .endAddr                           = 0x200080BFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_R,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_R,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

    .regDescCfgInfo[MPUDRV_CH6] = {
                                   .startAddr                         = 0x20008280UL,
                                   .endAddr                           = 0x200082BFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_R,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_R,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD4 Config, CPU access Sramu right Write */
    .regDescCfgInfo[MPUDRV_CH7] = {
                                   .startAddr                         = 0x200080C0UL,
                                   .endAddr                           = 0x200080FFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_W,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_W,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

    .regDescCfgInfo[MPUDRV_CH8] = {
                                   .startAddr                         = 0x200082C0UL,
                                   .endAddr                           = 0x200082FFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_W,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_W,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },
 /* RGD5 Config, CPU access Sramu right X */
    .regDescCfgInfo[MPUDRV_CH9] = {
                                   .startAddr                         = 0x20008100UL,
                                   .endAddr                           = 0x2000813FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_X,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_X,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

    .regDescCfgInfo[MPUDRV_CH10] = {
                                   .startAddr                         = 0x20008300UL,
                                   .endAddr                           = 0x2000833FUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_X,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_X,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD11 Config, CPU access Flash(code area) right RWX */
    .regDescCfgInfo[MPUDRV_CH11] = {
                                   .startAddr                         = 0,
                                   .endAddr                           = 0x600000UL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD12 Config, CPU access SRAML right RWX */
    .regDescCfgInfo[MPUDRV_CH12] = {
                                   .startAddr                         = 0x1FFF0000UL,
                                   .endAddr                           = 0x1FFFFFFFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD13 Config, CPU access Sraml(code area) right RWX */
    .regDescCfgInfo[MPUDRV_CH13] = {
                                   .startAddr                         = 0x20000000UL,
                                   .endAddr                           = 0x20007FFFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD14 Config, CPU access right RWX */
    .regDescCfgInfo[MPUDRV_CH14] = {
                                   /* ARM_LIB_STACK at 0x2000E800 */
        .startAddr                         = 0x20008400UL,
                                   .endAddr                           = 0xFFFFFFFFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD15 Config, CPU access right RWX */
    .regDescCfgInfo[MPUDRV_CH15] = {
                                   .startAddr                         = 0x1000EC00UL,
                                   .endAddr                           = 0x14FFFFFFUL,
                                   .masterAccRight[MPUDRV_MASTER_CPU] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .masterAccRight[MPUDRV_MASTER_DEBUGGER] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   }
};

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Mpu_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/* SVC Exception interrupt */
void SVC_Handler(void)
{
    /* Switch to supervisor mode need to be done through an exception handler*/
    CpuDrv_ChangeToSupervisorMode();
}

/*! \brief The MPU interrupt handle function.
 * \param[in] none
 * \return none
 */
void HardFault_Handler(void)
{
    g_hardFaultCnt++;

    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, true);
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
    Mpu_Init();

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

    /* enable MPU config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_MPU, &clockConfig);
}

/*! \brief The mpu config for the project.
 * \param[in] none
 * \return none
 */
static void Mpu_Init(void)
{
    volatile uint32_t temp = 0;

    /* CPU enter supervisior mode */
    CpuDrv_EnterSupervisorMode();

    /* config RGD 11 ~ 15, guarantee master in normal work */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH11], MPUDRV_CH11, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH12], MPUDRV_CH12, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH13], MPUDRV_CH13, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH14], MPUDRV_CH14, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH15], MPUDRV_CH15, false);

    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);

    /* RWX */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH1], MPUDRV_CH1, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH2], MPUDRV_CH2, false);
    temp          = g_varSramuRwx;
    g_varSramuRwx = temp + 1;
    funcSramuRwxExcute();

    /* NONE */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH3], MPUDRV_CH3, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH4], MPUDRV_CH4, false);

    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    temp = g_varSramuNone;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    g_varSramuNone = temp + 1;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSramuNoneExcute();

    /* R */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH5], MPUDRV_CH5, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH6], MPUDRV_CH6, false);
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    temp = g_varSramuR;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    g_varSramuR = temp + 1;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSramuRExcute();

    /* W */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH7], MPUDRV_CH7, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH8], MPUDRV_CH8, false);
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    temp = g_varSramuW;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    g_varSramuW = temp + 1;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSramuWExcute();

    /* X */
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH9], MPUDRV_CH9, false);
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH10], MPUDRV_CH10, false);
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    temp = g_varSramuX;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    g_varSramuX = temp + 1;
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSramuXExcute();

    /* RX */
    g_userConfig.regDescCfgInfo[MPUDRV_CH10].masterAccRight[MPUDRV_MASTER_CPU].masterUserAccRight      = MPUDRV_USER_RX;
    g_userConfig.regDescCfgInfo[MPUDRV_CH10].masterAccRight[MPUDRV_MASTER_DEBUGGER].masterUserAccRight = MPUDRV_USER_RX;
    MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[MPUDRV_CH10], MPUDRV_CH10, false);
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSramuXExcute();
}
