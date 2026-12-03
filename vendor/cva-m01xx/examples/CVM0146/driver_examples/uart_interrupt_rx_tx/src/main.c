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

/*! \brief This example is a simple example of implementing UART interrupt sending and receiving
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define UART_DATA_BUFFER_SIZE          (16u)


/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

uint8_t uartTxData[UART_DATA_BUFFER_SIZE] = {0};
uint8_t uartRxData[UART_DATA_BUFFER_SIZE] = {0};
uint8_t txCnt = 0;
uint8_t rxCnt = 0;

/*******************************************************************************
 * the constants
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief The uart2 receive interrupt handling function.
 * \param[in] none
 * \return none
 */
void Uart2_TxIsrRoutine(void)
{
    uint8_t i = 0;
    uint8_t tTxFreeCnt = 0;

    if(UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_TC))
    {
        /* Clear Transmission complete interrupt Flag */
        UartDrv_ClearStatus(&mcu.uartDrv2, UARTDRV_STATUS_TC);

        if(UartDrv_IsInterruptEnabled(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_COMPLETE))
        {
            if(txCnt >= UART_DATA_BUFFER_SIZE)
            {
                txCnt = 0;
                UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_COMPLETE, false);
            }
        }
    }

    if (UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_TDRE))
    {
        if(txCnt < UART_DATA_BUFFER_SIZE)
        {
            if(UartDrv_IsInterruptEnabled(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_EMPTY))
            {
                tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv2);

                for(i = 0; i < tTxFreeCnt; i++)
                {
                    UartDrv_TxData(&mcu.uartDrv2, uartTxData[txCnt]);
                    txCnt++;
                    if(txCnt >= UART_DATA_BUFFER_SIZE)
                    {
                        UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_EMPTY, false);

                        /* Clear Transmission complete interrupt Flag */
                        UartDrv_ClearStatus(&mcu.uartDrv2, UARTDRV_STATUS_TC);

                        UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_COMPLETE, true);

                        break;
                    }
                }
            }
        }
    }
}

/*! \brief The uart2 send interrupt handling function.
 * \param[in] none
 * \return none
 */
void Uart2_RxIsrRoutine(void)
{
    uint8_t tRxCnt = 0;
    uint8_t i = 0;
    uint16_t tRxData[4] = { 0 };

    if(UartDrv_GetStatus(&mcu.uartDrv2, UARTDRV_STATUS_RDRF))
    {
        if(UartDrv_IsInterruptEnabled(&mcu.uartDrv2, UARTDRV_ISR_SRC_RX_FULL))
        {
            tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv2);
            for(i = 0; i < tRxCnt; i++)
            {
                tRxData[i] = UartDrv_RxData(&mcu.uartDrv2) & 0xFF;   /* polyspace DEFECT:OUT_BOUND_ARRAY [No action planned:High] "Still reserve because max rxcounter is 4" */
            }

            for(i = 0; i < tRxCnt; i++)
            {
                uartRxData[rxCnt] = (uint8_t)(tRxData[i]);   /* polyspace DEFECT:OUT_BOUND_ARRAY [No action planned:High] "Still reserve because max rxcounter is 4" */
                rxCnt++;
                if(rxCnt >= UART_DATA_BUFFER_SIZE)
                {
                    memcpy(uartTxData, uartRxData, UART_DATA_BUFFER_SIZE);
                    UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_EMPTY, true);
                    rxCnt = 0;
                }
            }


        }
    }
}

/*! \brief The uart2 interrupt handling function.
 * \param[in] none
 * \return none
 */
void UART2_RxTx_Handler(void)
{
    Uart2_TxIsrRoutine();
    Uart2_RxIsrRoutine();
}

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
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* SOSC_DIV2 For Uart2 module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC_DIV2;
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

    /* PORT and pins as ALT3 (UART tx rx) */
    /* Uart2 rx */
    PinsDrv_SetMuxModeSel(&mcu.ptd, 17, PINSDRV_MUX_ALT3);
    /* Uart2 tx */
    PinsDrv_SetMuxModeSel(&mcu.pte, 12, PINSDRV_MUX_ALT3);

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = 115200;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART2, &uartInitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv2, &uartInitCfg);

    UartDrv_SetTxWater(&mcu.uartDrv2, 0);
    UartDrv_SetRxWater(&mcu.uartDrv2, 0);

    UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_RX_FULL, true);

    /* Enable all the uart2 interrupts in the NVIC interrupt controller */
    IrqDrv_EnableIrq(UART2_RxTx_IRQn);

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
    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK config */
    Clock_Config();

    /*UART init */
    Uart2_Init();

    /*enable UART send register empty interrupt to start data interrupt send */
    UartDrv_SetInterruptReq(&mcu.uartDrv2, UARTDRV_ISR_SRC_TX_EMPTY, true);

    while(1)
    {
        ;
    }
}
