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

/*! \brief master access sram protected by mpu
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/* default data */
#define DEFAULT_CHECK_VAL (0xAAAAAAAAUL)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
/************************************************************************************************
 *
 * MPU Configuration
 *
 *  ----------------------------------------------------------------------------------------------
 *  | NAME     |  RGDn  |       Access right RWX       |   RGDn  |       Access right NONE       |
 *  ----------------------------------------------------------------------------------------------
 *  | ALL      |  RGD0  |       All Area Access Allow : 0~0xFFFFFFFF                             |
 *  ----------------------------------------------------------------------------------------------
 *  | Flash    |  RGD1  |       Flash code Access Allow:  0x00000~0x18000                        |
 *  ----------------------------------------------------------------------------------------------
 *  | Flash    |  RGD2  |       Flash Access Allow:  0x35000~0x37000                             |
 *  ----------------------------------------------------------------------------------------------
 *  | Sram     |  RGD3  |       Sram Access: 0x20000000~0x20005000                               |
 *  ----------------------------------------------------------------------------------------------
 *  | Sram     |  RGD4  |       Sram Access: 0x20005000~0x20006400                               |
 *  ----------------------------------------------------------------------------------------------
 *  | Sram     |  RGD5  |       Sram Access: 0x30000000~0xFFFFFFFF                               |
 *  ----------------------------------------------------------------------------------------------
 *  | Sram     |  RGD6  |       Sram Protect: 0x20005000~0x200051FF                              |
 *  ----------------------------------------------------------------------------------------------
 *  | Sram     |  RGD7  |       Sram Protect: 0x20005100~0x200052FF                              |
 *  ----------------------------------------------------------------------------------------------
 *
 *************************************************************************************************/

/* Instance of MCU */
McuType mcu;

MpuDrv_ConfigType g_userConfig = {
  /* RGD1 CPU Normal Run Flash Access */
    .regDescCfgInfo[MPUDRV_CH1] = {
                                   .startAddr                         = 0x00000UL,
                                   .endAddr                           = 0x18000UL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD2 CPU Normal Run SRAM Access */
    .regDescCfgInfo[MPUDRV_CH2] = {
                                   .startAddr                         = 0x35000UL,
                                   .endAddr                           = 0x37000UL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD3 CPU Normal Run SRAM Access */
    .regDescCfgInfo[MPUDRV_CH3] = {
                                   .startAddr                         = 0x20000000UL,
                                   .endAddr                           = 0x20004FFCUL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },
 /* RGD4 Normal Run SRAM Access */
    .regDescCfgInfo[MPUDRV_CH4] = {
                                   .startAddr                         = 0x20006000UL,
                                   .endAddr                           = 0x20006400UL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD5 All region allow */
    .regDescCfgInfo[MPUDRV_CH5] = {
                                   .startAddr                         = 0x30000000UL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_RWX,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD6 Flash Protect None */
    .regDescCfgInfo[MPUDRV_CH6] = {
                                   .startAddr                         = 0x20005000UL,
                                   .endAddr                           = 0x200051FCUL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   },

 /* RGD7 Flash Protect None RGD1 */
    .regDescCfgInfo[MPUDRV_CH7] = {
                                   .startAddr                         = 0x20005100UL,
                                   .endAddr                           = 0x200052FCUL,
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
                                   .masterAccRight[MPUDRV_MASTER_DMA] = {
            .masterPrivilegeAccRight = MPUDRV_SUPERVISOR_SAME_AS_USER,
            .masterUserAccRight      = MPUDRV_USER_NONE,
            .pidFlagEnable           = false,
        },
                                   .chnEnable = true,
                                   .pidMask   = 0,
                                   .pidNumber = 0,
                                   }
};

/* SRAMU front door variables and function objects allocation */
__attribute__((section(".SRAM_NONE_RGD1"))) uint32_t varSRAM_sReg_noAcc_rgd1 = DEFAULT_CHECK_VAL;
__attribute__((section(".SRAM_NONE_RGD2"))) uint32_t varSRAM_sReg_noAcc_rgd2 = DEFAULT_CHECK_VAL;
__attribute__((section(".SRAM_NONE_FUNC"))) void     funcSRAM_sReg(void)
{
    /* polyspace-begin DEFECT:USELESS_WRITE [No action planned:Low] "Still keep though it's unused" */
    uint8_t testVar = 0;

    testVar++;
    /* polyspace-end DEFECT:USELESS_WRITE [No action planned:Low] "Still keep though it's unused" */
}

uint32_t g_hardFaultCnt = 0;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void SVC_Handler(void)
{
    /* Switch to supervisor mode need to be done through an exception handler*/
    CpuDrv_ChangeToSupervisorMode();
}

void HardFault_Handler(void)
{
    g_hardFaultCnt++;

    /* Enable Master access all right */
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, true);
}

void Mpu_InitConfig(void)
{
    uint8_t i;

    for(i = 1; i < MPUDRV_CHMAX; i++)
    {
        MpuDrv_SetRegDescChnCfg(&mcu.mpuDrv, &g_userConfig.regDescCfgInfo[i], (MpuDrv_RegDescChnNumType)i, false);
    }
}

void clock_init(void)
{
    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable MPU config clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_MPU, &clockConfig);
}

int main(void)
{
    uint32_t temp = 0x55AA55AA;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* peripheral init */
    clock_init();

    /* CPU enter supervisor mode */
    CpuDrv_EnterSupervisorMode();

    /*MPU Config*/
    Mpu_InitConfig();

    /* R protect */
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    temp = varSRAM_sReg_noAcc_rgd1;

    /* W protect */
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    varSRAM_sReg_noAcc_rgd2 = temp;

    /* X protect */
    MpuDrv_EnableRegDescChn(&mcu.mpuDrv, MPUDRV_CH0, false);
    funcSRAM_sReg();

    /* forever loop */
    for(;;)
    {
    }
}
