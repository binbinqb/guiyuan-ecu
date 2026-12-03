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

/*! \brief this example shows how to use the touch lib for touch low power.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"
#include "bsp.h"
#include "touch_config.h"
#include "touch_widget_config.h"


/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/* Instance of MCU */
McuType mcu;
TouchDrvType touchDrv;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void Clock_Init(void)
{
    __asm("cpsid i");
    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Setup the PLL div clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV, &clockConfig);

    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);

    /* Enable the clock for ADC */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ADC, &clockConfig);

    /* Enable the clock for touch */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_TOUCH, &clockConfig);

    /* Enable the clock for uart0 */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART1, &clockConfig);
    
    __asm("cpsie i");
}

volatile uint8_t g_touchIrqFlag = 0;

void TouchIrqHandler(uint32_t irqState)
{
    g_touchIrqFlag = 1;
}

void TOUCH_Handler(void)
{
    /* Release the pad keep feature */
    PowerDrv_ReleasePadKeep(&mcu.powerDrv);
    
    uint32_t irqState = TouchDrv_GetIrqState(&touchDrv);
    TouchDrv_CleanIrqState(&touchDrv);
    TouchIrqHandler(irqState); 
}

void Touch_Init(void)
{
    PinsDrv_SetMuxModeSel(&mcu.ptc, 4, PINSDRV_PIN_DISABLED);   //S1-TX, TK20
    PinsDrv_SetMuxModeSel(&mcu.ptc, 5, PINSDRV_PIN_DISABLED);   //S1-RX, TK21
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_PIN_DISABLED);   //S2-RX, TK05
    PinsDrv_SetMuxModeSel(&mcu.ptb, 4, PINSDRV_PIN_DISABLED);   //S3-TX, TK04
    PinsDrv_SetMuxModeSel(&mcu.ptb, 3, PINSDRV_PIN_DISABLED);   //S3-RX, TK03
    PinsDrv_SetMuxModeSel(&mcu.ptc, 6, PINSDRV_PIN_DISABLED);   //S4, TK22
    PinsDrv_SetMuxModeSel(&mcu.ptb, 13, PINSDRV_PIN_DISABLED);  //S5, TK13
    PinsDrv_SetMuxModeSel(&mcu.ptb, 6, PINSDRV_PIN_DISABLED);   //S6, TK06
    PinsDrv_SetMuxModeSel(&mcu.ptb, 7, PINSDRV_PIN_DISABLED);   //S7, TK07
    PinsDrv_SetMuxModeSel(&mcu.ptb, 8, PINSDRV_PIN_DISABLED);   //S8, TK08
    PinsDrv_SetMuxModeSel(&mcu.ptb, 12, PINSDRV_PIN_DISABLED);  //SHD, TK12

#ifdef TOUCH_TUNER
    TouchTrx_RegisterTxFun(BspUart_Send);
#endif

    /* Initializes the Touch button module */
    ButtonDrv_Init(NULL, &g_button_cfg);

    /* Initialize touch driver */
    TouchDrv_Init(&touchDrv);

    TouchDrv_Configure(&touchDrv, &g_touchCfg);

    TouchDrv_Calibration(&touchDrv, 8192);
    TouchDrv_CleanIrqState(&touchDrv);
    TouchDrv_Start(&touchDrv, TOUCHDRV_AUTO_MODE);
    g_touchIrqFlag = 0;

    /* touch IRQ enable */
    NVIC_EnableIRQ(TOUCH_IRQn);
}

/*! \brief Clock config for enter standby
 *
 * This function for clock config before enter standby
 */
void ClockConfig_BeforeEnterStandby(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    __asm("cpsid i");

    /* Setup the system clock */
    clockConfig.source = CLOCKDRV_SIRC;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SYS, &clockConfig);

    /* Setup the core clock */
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CORE, &clockConfig);

    /* Setup the bus clock */
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_APB, &clockConfig);

    /* Setup the SIRC DIV clock */
    clockConfig.gating = true;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SIRC_DIV, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);

    /* Disable the system crystal oscillator clock*/
    clockConfig.gating = false;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);

    /* Disable the PLL clock*/
    clockConfig.gating = false;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.mult = 40;
    clockConfig.pllConfig.outDiv = 1;
    clockConfig.pllConfig.preDiv = 1;
    clockConfig.pllConfig.postDiv = 4;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL, &clockConfig);
    
    /* Disable the PLL DIV2 clock*/
    clockConfig.gating = false;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV, &clockConfig);

    __asm("cpsie i");
}

/*! \brief Clock config for exit standby
 *
 * This function for clock config after exit standby
 */
void ClockConfig_AfterExitStandby(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    __asm("cpsid i");

    /* Setup the system crystal oscillator clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);

    /* Final PLL output frequency is 16M(SOSC) * 40 / 4 / 2 = 80M */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.mult = 40;
    clockConfig.pllConfig.outDiv = 1;
    clockConfig.pllConfig.preDiv = 1;
    clockConfig.pllConfig.postDiv = 4;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL, &clockConfig);

    /* Setup the PLL div clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV, &clockConfig);

    /* Enable the clock for all ports */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);

    /* Enable the clock for ADC */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SIRC;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_ADC, &clockConfig);

    /* Enable the clock for touch */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_TOUCH, &clockConfig);

    /* Enable the clock for uart0 */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART1, &clockConfig);

    __asm("cpsie i");
}

/*! \brief Touch separately auto-detection in low-power mode
 *
 * This function automatic touch separately detection in low-power mode
 */
void LowPower_SeparatelyAutoDetecion(void)
{   
    /* Stop touch sampling and detection */
    TouchDrv_Stop(&touchDrv);
    /* Configures the Touch module */
    TouchDrv_Configure(&touchDrv, &g_touchCfg2);
    /* Calibration the touch sensor */
    TouchDrv_Calibration(&touchDrv, 8192);
    /* Start touch sampling and detection */
    TouchDrv_Start(&touchDrv, TOUCHDRV_AUTO_MODE);

    /* Deinitialize the bsp delay */
    BspDelay_DeInit();

    printf("\r\nEnter Standby Mode! \r\n");
    printf("Detect phase0/1/2 touch state [separately] by Auto-Detection. \r\n");
 
    /* Clock config before enter standby */
    ClockConfig_BeforeEnterStandby();
    
    /* Enable the TOUCH module to work in STANDBY mode. */
    // PowerDrv_UnlockRegWriteAccess(&mcu.powerDrv);
    // PmcReg_SetTklpTkLpen(mcu.powerDrv.pmcReg, 1);
    // PowerDrv_LockRegWriteAccess(&mcu.powerDrv);

    /*Select the handshake window time between PMC and CPU.*/
    //PowerDrv_SetHandShakeValidTime(&mcu.powerDrv, 21 * 128); //21ms

    /* Set the power mode to standby mode */
    PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION_WITH_TOUCH);
    
    /* Clock config after exit standby */
    ClockConfig_AfterExitStandby();
    
    /* Initialize the bsp led */
    BspLed_Init();
    /* Initialize the bsp uart */
    BspUart_Init();
    /* Initialize the bsp delay */
    BspDelay_Init();

    if (TouchDrv_GetProxState(&touchDrv) == TOUCHDRV_Phase0_MASK)
    {
        printf("\r\nWakeup by phase0 \r\n");
    }
    else if (TouchDrv_GetProxState(&touchDrv) == TOUCHDRV_Phase1_MASK)
    {
        printf("\r\nWakeup by phase1 \r\n");
    }
    else if (TouchDrv_GetProxState(&touchDrv) == TOUCHDRV_Phase2_MASK)
    {
        printf("\r\nWakeup by phase2 \r\n");
    }

    printf("\r\nEnter run Mode!\r\n");

    /* Initializes the Touch button module */
    ButtonDrv_Init(NULL, &g_button_cfg);
    /* Stop touch sampling and detection */
    TouchDrv_Stop(&touchDrv);
    /* Configures the Touch module */
    TouchDrv_Configure(&touchDrv, &g_touchCfg);
    /* Calibration the touch sensor */
    TouchDrv_Calibration(&touchDrv, 8192);
		
    TouchDrv_Start(&touchDrv, TOUCHDRV_AUTO_MODE);
}
/*! \brief Touch parallelly auto-detection in low-power mode
 *
 * This function automatic touch parallelly detection in low-power mode
 */
void LowPower_ParallellyAutoDetecion(void)
{
    /* Stop touch sampling and detection */
    TouchDrv_Stop(&touchDrv);
    /* Configures the Touch module */
    TouchDrv_Configure(&touchDrv, &g_touchCfg1);
    /* Calibration the touch sensor */
    TouchDrv_Calibration(&touchDrv, 8192);
    /* Start touch sampling and detection */
    TouchDrv_Start(&touchDrv, TOUCHDRV_AUTO_MODE);

    /* Deinitialize the bsp delay */
    BspDelay_DeInit();

    printf("\r\nEnter Standby Mode! \r\n");
    printf("Detect phase0/1/2 touch state [parallelly] by Auto-Detection. \r\n");
    /* Clock config before enter standby */
    ClockConfig_BeforeEnterStandby();

    /* Enable the TOUCH module to work in STANDBY mode. */
    // PowerDrv_UnlockRegWriteAccess(&mcu.powerDrv);
    // PmcReg_SetTklpTkLpen(mcu.powerDrv.pmcReg, 1);
    // PowerDrv_LockRegWriteAccess(&mcu.powerDrv);

    /*Select the handshake window time between PMC and CPU.*/
    //PowerDrv_SetHandShakeValidTime(&mcu.powerDrv, 21 * 128); //21ms

    /* Set the power mode to standby mode */
    PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION_WITH_TOUCH);

    /* Clock config after exit standby */
    ClockConfig_AfterExitStandby();

    /* Initialize the bsp led */
    BspLed_Init();
    /* Initialize the bsp uart */
    BspUart_Init();
    /* Initialize the bsp delay */
    BspDelay_Init();

    printf("\r\nWakeup by Unknown \r\n");
    printf("\r\nEnter Run Mode \r\n");

    /* Initializes the Touch button module */
    ButtonDrv_Init(NULL, &g_button_cfg);
    /* Stop touch sampling and detection */
    TouchDrv_Stop(&touchDrv);
    /* Configures the Touch module */
    TouchDrv_Configure(&touchDrv, &g_touchCfg);
    /* Calibration the touch sensor */
    TouchDrv_Calibration(&touchDrv, 8192);
		
    TouchDrv_Start(&touchDrv, TOUCHDRV_AUTO_MODE);
}



void Touch_Loop(void)
{
    static int standby_count = 0;
    if (g_touchIrqFlag)
    {
        /* Definition buffer of touch driver information */
        TouchDrv_InfoType info = {0};
        int16_t raw[TOUCH_SCAN_PHASE_NUM] = {0};
        int16_t base[TOUCH_SCAN_PHASE_NUM] = {0};
        int16_t diff[TOUCH_SCAN_PHASE_NUM] = {0};

        /* Definition buffer of touch event */
        uint8_t ext_info[2] = {0};

        g_touchIrqFlag = 0;

        /* Get touch irq state */
        info.irqState = TouchDrv_GetIrqState(&touchDrv);
        /* Get touch proximity state */
        info.proxState = TouchDrv_GetProxState(&touchDrv);

        /* Get touch raw data */ 
        TouchDrv_GetRawdata(&touchDrv, 0, APP_TOUCH_SCAN_PHASE_NUM, raw); 
        /* Get touch diff */ 
        TouchDrv_GetDiffdata(&touchDrv, 0, APP_TOUCH_SCAN_PHASE_NUM, diff);
        /* Get touch base */
        TouchDrv_GetBasedata(&touchDrv, 0, APP_TOUCH_SCAN_PHASE_NUM, base);

        for (uint16_t index  = 8; index < TOUCH_SCAN_PHASE_NUM; index++)
        {
            raw[index] = raw[0];
            base[index] = base[0];
            diff[index] = diff[0];
        }

        info.raw = raw;
        info.base = base;
        info.diff = diff;

        /* Button detection process */
        ButtonDrv_Process(NULL, &info);

        /* Get S1 event */
        if (ButtonDrv_GetButtonEvent(NULL, 0) == BUTTON_STATE_ON)
        {
            BSP_GREEN_LED_ON();
        }
        else if (ButtonDrv_GetButtonEvent(NULL, 0) == BUTTON_STATE_OFF)
        {
            BSP_GREEN_LED_OFF();
        }

        /* Get S2 event */
        if (ButtonDrv_GetButtonEvent(NULL, 1) == BUTTON_STATE_ON)
        {
            BSP_RED_LED_ON();
        }
        else if (ButtonDrv_GetButtonEvent(NULL, 1) == BUTTON_STATE_OFF)
        {
            BSP_RED_LED_OFF();
        }

        /* Get S3 event */
        if (ButtonDrv_GetButtonEvent(NULL, 2) == BUTTON_STATE_ON)
        {
            BSP_BLUE_LED_ON();
        }
        else if (ButtonDrv_GetButtonEvent(NULL, 2) == BUTTON_STATE_OFF)
        {
            BSP_BLUE_LED_OFF();
        }

        for (uint8_t index = 0; index < APP_TOUCH_SCAN_PHASE_NUM; index++)
        {
            if (ButtonDrv_GetButtonEvent(NULL, index) != BUTTON_STATE_OFF)
            {
                info.proxState |= (0x01 << index);
            }

            raw[index]  = ButtonDrv_GetButtonElemRawData(NULL, index, 0);
            base[index] = ButtonDrv_GetButtonElemBaseData(NULL, index, 0);
            diff[index] = ButtonDrv_GetButtonElemDiffData(NULL, index, 0);
        }

        /*Start counting when there is no touch detected, and enter low_power mode when a timeout occurs.*/
		if(!info.proxState)
		{
		    standby_count++;
		}
		else
		{
		    standby_count = 0;
		}
			

    #ifdef TOUCH_TUNER
        TouchTrx_SendInfo(&info, ext_info, 0);
    #endif    
    }

#ifdef TOUCH_TUNER
    /* Handle communication for touch-tool */
    TouchTrx_Handler();
#endif
    /*Enter low power mode if no touch is detected for 6 seconds.*/
	if(standby_count >= 600)
	{
		LowPower_SeparatelyAutoDetecion();
		standby_count = 0;
	} 
}

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* Release padkeep if wakeup by reset */
    PowerDrv_ReleasePadKeep(&mcu.powerDrv);

    /* Initialize the bsp delay */
    BspDelay_Init();

    /* Initialize the bsp rgb leds */
    BspRgb_Init();

    /* Initialize the bsp led */
    BspLed_Init();

#ifdef TOUCH_TUNER
    /* Initialize the bsp uart */
    BspUart_Init();
#endif

    printf("Hello, This is CVA [CVM012x]!\r\n");

    /* Initialize touch */
    Touch_Init();

    /* forever loop */
    for (;;)
    {
        /* Polling touch irq */
        Touch_Loop();
    }
}
