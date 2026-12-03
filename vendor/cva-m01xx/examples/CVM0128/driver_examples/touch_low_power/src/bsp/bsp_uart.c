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

#include "bsp_uart.h"
#include "touch_trx.h"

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
#ifdef TOUCH_TUNER
/*! \brief The uart1 send interrupt handling function.
 * \param[in] none
 * \return none
 */
void Uart1_RxIsrRoutine(void)
{
    uint8_t tRxCnt = 0;
    uint8_t i = 0;

    if (UartDrv_GetStatus(&mcu.uartDrv1, UARTDRV_STATUS_RDRF))
    {
        if(UartReg_GetRxBufferFullIsrIsEnabled(mcu.uartDrv1.reg) == true)
        {
            uint16_t tRxData[7] = { 0 };

            tRxCnt = UartReg_GetRxCounter(mcu.uartDrv1.reg);

            for (i = 0; i < tRxCnt; i++)
            {
                tRxData[i] = UartDrv_RxData(&mcu.uartDrv1) & 0xFF;
                TouchTrx_Parse(tRxData[i]);
            }
        }
    }
}

/*! \brief The uart0 interrupt handling function.
 * \param[in] none
 * \return none
 */
void UART1_RxTx_Handler(void)
{
    Uart1_RxIsrRoutine();
}

/*! \brief The uart1 init function.
 * \param[in] none
 * \return none
 */
static void Uart1_Init(void)
{
    UartDrv_InitCfgType uartInitCfg;

    /* Uart1 rx */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 9, PINSDRV_MUX_ALT5);
    /* Uart1 tx */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 8, PINSDRV_MUX_ALT5);

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = 115200;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART1, &uartInitCfg.basicParameters.busClockFreq);

    uartInitCfg.extendParameters.rxTimeoutBitsCnt = 0x00FF;
    uartInitCfg.extendParameters.linBaudrateRxTimeoutBitsNum = 0X64;
    uartInitCfg.extendFeatures.dataInvertEn = false;
    uartInitCfg.extendFeatures.linBaudrateAutoDetectEn = false;
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv1, &uartInitCfg);

    UartReg_EnableModule(mcu.uartDrv1.reg, false);
    UartReg_SetTxWater(mcu.uartDrv1.reg, 0);
    UartReg_SetRxWater(mcu.uartDrv1.reg, 0);
    UartDrv_SetInterruptReq(&mcu.uartDrv1, UARTDRV_ISR_SRC_ALL, false);
    UartDrv_SetInterruptReq(&mcu.uartDrv1, UARTDRV_ISR_SRC_RX_FULL, true);
    UartReg_EnableModule(mcu.uartDrv1.reg, true);

    /* Enable all the uart0 interrupts in the NVIC interrupt controller */
    IrqDrv_EnableIrq(UART1_RxTx_IRQn);
}

void BspUart_Init(void)
{
    Uart1_Init();
}

int8_t BspUart_Send(uint8_t buf[], uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        while (UartDrv_GetStatus(&mcu.uartDrv1, UARTDRV_STATUS_TDRE) == false)
        {
        }
        UartDrv_TxData(&mcu.uartDrv1, buf[i]);
    }

    return 0;
}

int fputc(int ch, FILE *f)
{
    UartDrv_TxData(&mcu.uartDrv1, ch);
    while(UartDrv_GetStatus(&mcu.uartDrv1, UARTDRV_STATUS_TC) == false);

    return ch;
}
#else
int fputc(int ch, FILE *f)
{
    return ch;
}
#endif
