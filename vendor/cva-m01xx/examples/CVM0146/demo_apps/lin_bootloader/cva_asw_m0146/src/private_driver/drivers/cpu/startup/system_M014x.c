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

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "drivers/cpu/startup/system_M014x.h"
#include "drivers/cpu/cpu_drv.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/

void SystemInit(void)
{
#if 0
    /* Enable cache */
    *((volatile uint32_t *)0xE0082000u) = 0x3C7;
    /* Enable PFLASH prefetch */
    SimReg_SetFlashPflsPfbEn(SIM, 1);

    /* Setup the clock */
    RcsmReg_SetLockKey(RCSM, 0x43524155); /* Unlock RCSM */
    ScgReg_SetLockKey(SCG, 0x53436D65); /* Unlock SCG */

#if defined (_USE_EXT_OSC_) && (_USE_EXT_OSC_ == 1U)
    /* Use External oscillator */
    
    uint8_t soscRange = CPU_XTAL_CLK_HZ==4000000 ? 0 :
                        (CPU_XTAL_CLK_HZ<=8000000 ? 1 :
                        (CPU_XTAL_CLK_HZ<=24000000 ? 2 : 3));
    RcsmReg_SetCtrl1SoscRange(RCSM, soscRange); /* set SOSC frequency range*/
    RcsmReg_SetSrcEnSosc(RCSM, 1); /* enable SOSC */
    while(RcsmReg_GetStSoscRdy(RCSM) == 0); /* wait until SOSC is ready */
    
    /* Configure PLL */
    RcsmReg_SetSrcEnPll(RCSM, 0); /* Disable PLL first */
    /* RCSM PLL configuration:
     * - PLL input clock source : SOSC
     * - PLL pre-divider : 1
     * - feedback divider : 45
     * - PLL Feedback clock divider pre-scaler : 1
     * - PLL post-divider setting : 3
     */
    RcsmReg_SetCtrl2PllClkIn(RCSM, 0);
    RcsmReg_SetCtrl2PllPreDiv(RCSM, 0);
    RcsmReg_SetCtrl2PllM(RCSM, 45);
    RcsmReg_SetCtrl2PllFbkSel(RCSM, 0);
    RcsmReg_SetCtrl2PllPosDiv(RCSM, 3);
    /* SCG PLL configuration:
     * - PLL DIV1 clock divider : 1
     * - PLL DIV2 clock divider : 1
     */
    ScgReg_SetPllCfgDivPllDiv1(SCG, 0);
    ScgReg_SetPllCfgDivPllDiv2(SCG, 0);
    /* Enable PLL */
    RcsmReg_SetSrcEnPll(RCSM, 1);
    while(RcsmReg_GetStPllLock(RCSM) == 0); /* Wait until PLL is locked */

    /* Set Core and APB clock source divider */
    ScgReg_SetCsrDivCore(SCG, 0); /* Divide-by-1 */
    ScgReg_SetCsrDivApb(SCG, 1);  /* Divide-by-2 */

    /* Flash max frequency is 48M, so set to 40M */
    RcsmReg_SetClkCfgDivFls(RCSM, 2); /* Divide-by-3 */
    /* Flash AHB bus read access time configure */
    FtfcReg_SetCt2RdAhbT(FTFC, 2); /* 160M->3, 120M->2, 80M->1, 48M->0 */

    /* Set Core clock source to PLL */
    ScgReg_SetCsrSrcSys(SCG, 2); // select pll as clock source
#else
    /* Use on-chip internal clock */

    /* Configure PLL */
    RcsmReg_SetSrcEnPll(RCSM, 0); /* Disable PLL first */
    /* RCSM PLL configuration:
     * - PLL input clock source : FIRC
     * - PLL pre-divider : 1
     * - feedback divider : 15
     * - PLL Feedback clock divider pre-scaler : 1
     * - PLL post-divider setting : 3
     */
    RcsmReg_SetCtrl2PllClkIn(RCSM, 2);
    RcsmReg_SetCtrl2PllPreDiv(RCSM, 0);
    RcsmReg_SetCtrl2PllM(RCSM, 15);
    RcsmReg_SetCtrl2PllFbkSel(RCSM, 0);
    RcsmReg_SetCtrl2PllPosDiv(RCSM, 3);
    /* SCG PLL configuration:
     * - PLL DIV1 clock divider : 1
     * - PLL DIV2 clock divider : 1
     */
    ScgReg_SetPllCfgDivPllDiv1(SCG, 0);
    ScgReg_SetPllCfgDivPllDiv2(SCG, 0);
    /* Enable PLL */
    RcsmReg_SetSrcEnPll(RCSM, 1);
    while(RcsmReg_GetStPllLock(RCSM) == 0); /* Wait until PLL is locked */

    /* Set Core and APB clock source divider */
    ScgReg_SetCsrDivCore(SCG, 0); /* Divide-by-1 */
    ScgReg_SetCsrDivApb(SCG, 1);  /* Divide-by-2 */

    /* Flash max frequency is 48M, so set to 40M */
    RcsmReg_SetClkCfgDivFls(RCSM, 2); /* Divide-by-3 */
    /* Flash AHB bus read access time configure */
    FtfcReg_SetCt2RdAhbT(FTFC, 2); /* 160M->3, 120M->2, 80M->1, 48M->0 */

    /* Set Core clock source to PLL */
    ScgReg_SetCsrSrcSys(SCG, 2); // select pll as clock source
#endif

    /* Finish setting up the clock */
    RcsmReg_SetLockKey(RCSM, 0); /* lock RCSM */
    ScgReg_SetLockKey(SCG, 0); /* lock SCG */

    /* Enable FPU */
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));  /* set CP10 and CP11 Full Access */

    /*Release of all peripheral interview access*/
    *((volatile uint32_t *)0x40000020u) = 0;
    *((volatile uint32_t *)0x40000024u) = 0;
    *((volatile uint32_t *)0x40000028u) = 0;
    *((volatile uint32_t *)0x4000002Cu) = 0;
    *((volatile uint32_t *)0x40000030u) = 0;
    *((volatile uint32_t *)0x40000034u) = 0;
    *((volatile uint32_t *)0x40000038u) = 0;
    *((volatile uint32_t *)0x4000003Cu) = 0;

#endif

    /* Enable FPU */
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));  /* set CP10 and CP11 Full Access */
}

