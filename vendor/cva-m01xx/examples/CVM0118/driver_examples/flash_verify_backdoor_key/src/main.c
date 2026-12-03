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

/*! \brief This example is a simple example of implementing verify backdoor key
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include <string.h>

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define UART_DATA_BUFFER_SIZE           (16u)
#define KEY_START_CODE_SIZE             (20u)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

uint8_t uartTxData[UART_DATA_BUFFER_SIZE] = {0};
uint8_t uartRxData[UART_DATA_BUFFER_SIZE] = {0};

/*******************************************************************************
 * the constants
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The clock config function.
 * \param[in] none
 * \return none
 */
static void Clock_Config(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

#ifndef _USE_EXT_OSC_
    /* Setup the SOSC */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);
#endif

    /* Setup the SOSC_DIV2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* SOSC_DIV2 For Uart2 module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART2, &clockConfig);
}

/*! \brief The uart2 init function.
 * \param[in] none
 * \return none
 */
static void Uart2_Init(void)
{
    uint8_t     i = 0;
    UartDrv_InitCfgType uartInitCfg;

    /* Uart2 rx */
    PinsDrv_SetMuxModeSel(&mcu.pta, 12, PINSDRV_MUX_ALT3);
    /* Uart2 tx */
    PinsDrv_SetMuxModeSel(&mcu.pta, 13, PINSDRV_MUX_ALT3);

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = 115200;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART2, &uartInitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv2, &uartInitCfg);

    for(i = 0; i < UART_DATA_BUFFER_SIZE; i++)
    {
        uartTxData[i] = i + 0x50;
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * \return none
 */
int main(void)
{
    uint8_t i = 0;
    uint8_t j = 0;
    uint8_t tRxCnt = 0;
    uint8_t tRxData[UART_DATA_BUFFER_SIZE] = { 0 };
    static FlashDrv_ConfigType flashConfig;
    static uint8_t flashBackDoorKey[8]  =
    {
      0x27, 0xC0, 0x8F, 0xD2, 0xA0, 0xD3, 0x4D, 0xDC  //flash Back Door Key is same as phrase0 in pflash configuration field
    };
    char keyStartCode[KEY_START_CODE_SIZE] = "keyverifystart\r\n";
    char getKeyStartCode[KEY_START_CODE_SIZE] = {0};
    uint8_t receiveFlag = 0;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK config */
    Clock_Config();

    /*UART init */
    Uart2_Init();

    /* Initialize all MCU drivers: flash drv included */
    FlashDrv_GetDefaultConfig(&flashConfig);
    FlashDrv_Configure(&mcu.flashDrv, &flashConfig);

    for(i = 0; i < UART_DATA_BUFFER_SIZE; i++)
    {
        while(UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_TDRE) == false)
        {
        }
        UartDrv_TxData(&mcu.uartDrv2, uartTxData[i]);
    }

    while(1)
    {
        tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv2);
        if (tRxCnt > 0)
        {
            for (i = 0; i< tRxCnt; i++)
            {
                tRxData[i] = (uint8_t)(UartDrv_RxData(&mcu.uartDrv2) & 0xFF);
                if(tRxData[i] != '\n')
                {
                    getKeyStartCode[j] = tRxData[i];
                    j++;
                }
                else
                {
                    getKeyStartCode[j] = '\n';
                    getKeyStartCode[j+1] = '\0';
                    j = 0;
                    receiveFlag = 1;
                }
            }
            if(1 == receiveFlag)
            {
                receiveFlag = 0;

                if(0 == strcmp(keyStartCode,getKeyStartCode))
                {
                    FlashDrv_VerifyUserKey(&mcu.flashDrv, &flashBackDoorKey[0]);
                    UartDrv_TxData(&mcu.uartDrv2, 0x1);
                }

                for(i=0; i < KEY_START_CODE_SIZE; i++)
                {
                    getKeyStartCode[i] = '\0';
                }
            }
        }
    }
}
