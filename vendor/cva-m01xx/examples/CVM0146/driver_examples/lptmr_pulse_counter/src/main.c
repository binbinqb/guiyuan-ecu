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

/*! \brief LPTMR was used for external input pulse counting,
 *  each time the s2 key is pressed, the pulse count increases by 1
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

volatile uint32_t lptmrIrqCnt = 0;

bool cntUpdateFlag = false;

static uint32_t sysTickCnt = 0;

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
void LPTMR0_Handler(void)
{
    if(true == LptmrDrv_IsCompareEventAcvt(&mcu.lptmrDrv))
    {
        LptmrDrv_ClearCompareFlag(&mcu.lptmrDrv);
        cntUpdateFlag = true;
        lptmrIrqCnt++;
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable SIRC DIV2 clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV2, &clockConfig);

    /* enable LPTMR clock , 8MHz */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC_DIV2;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPTMR, &clockConfig);

    /* enable PORT clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);

    /* Setup the SOSC div2 clock, 8M */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);

    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &clockConfig);

    /* Setup the UART clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC_DIV2;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART1, &clockConfig);
}

/*! \brief The lptmr config for the project.
 * \param[in] none
 * \return none
 */
static void Lptmr_Init(void)
{
    LptmrDrv_ConfigType lptmrConfig;

    /* Configures the pin muxing , PTD5 is configed as LPTMR_ALT2*/
    PinsDrv_SetMuxModeSel(&mcu.ptd, 0x05, PINSDRV_MUX_ALT3);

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
    /* interrupt once every detected 1 pulses */
    lptmrConfig.compareValue = 1;
    lptmrConfig.pinSelect    = LPTMRDRV_PINSELECT_INPUT2;
    lptmrConfig.pinPolarity  = LPTMRDRV_PINPOLARITY_RISING;
    LptmrDrv_Configure(&mcu.lptmrDrv, &lptmrConfig);

    /* set preempt priority and sub priority */
    IrqDrv_SetPriority(LPTMR0_IRQn, 2, 2);

    /* enable interrupt */
    IrqDrv_EnableIrq(LPTMR0_IRQn);

    /* enable LPTMR */
    LptmrDrv_Enable(&mcu.lptmrDrv, true);
}

void SysTick_Handler(void)
{
    sysTickCnt++;
}

static void SysTick_Init(void)
{
    uint32_t cpuClockFrequency;

    while(ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &cpuClockFrequency) == false)
    {
    }

    SysTick_Config(cpuClockFrequency / 1000u);
    IrqDrv_EnableIrq(SysTick_IRQn);
}

static void MS_Delay(uint32_t ms)
{
    uint32_t startTick = sysTickCnt;

    while((sysTickCnt - startTick) < ms)
    {
    }
}

/*! \brief port init
 * \param[in] none
 * \return none
 */
static void port_Init(void)
{
    /* S2 Key */
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 12, 0);

    /* Wave generate pin to LPTMR module*/
    PinsDrv_SetMuxModeSel(&mcu.pta, 3, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 3, 1);
    PinsDrv_WritePin(&mcu.pta, 3, 1);
}

/*! \brief S2 Key Scan.
 * \param[in] none
 * return none
 */
static bool Key_Scan(void)
{
    if(0x00 == PinsDrv_ReadPin(&mcu.pta, 12))
    {
        MS_Delay(50);
        if(0x00 == PinsDrv_ReadPin(&mcu.pta, 12))
        {
            while(0x00 == PinsDrv_ReadPin(&mcu.pta, 12))
            {
            };
            return true;
        }
    }
    return false;
}

/*! \brief The main function for the project.
 * Each time the S2 key is pressed, the pulse count increases by 1
 * Connect PTA3 pin to PTD5
 * \param[in] none
 * return none
 */
int main(void)
{
    IrqDrv_DisableGlobalInterrupt();

    /* set priority group */
    IrqDrv_SetPriorityGrouping(0x05);

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* Port init */
    port_Init();

    /* System tick init */
    SysTick_Init();

    /* LPTMR init */
    Lptmr_Init();

    IrqDrv_EnableGlobalInterrupt();

    while(1)
    {
        if(true == Key_Scan())
        {
            PinsDrv_WritePin(&mcu.pta, 3, 0);
            MS_Delay(50);
            PinsDrv_WritePin(&mcu.pta, 3, 1);
            MS_Delay(50);
        }
        /* polyspace-begin DEFECT:DEAD_CODE [ Not a defect:Low ] "when the logic is true,the program will executes." */
        if(cntUpdateFlag)
        {
            cntUpdateFlag = false;
        }
        /* polyspace-end DEFECT:DEAD_CODE [ Not a defect:Low ] "when the logic is true,the program will executes." */
    }
}
