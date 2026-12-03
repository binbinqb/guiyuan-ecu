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

/*! \brief This example is a simple example of implementing UART DMA TX
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define DATA_BUFFER_SIZE (32u)
#define EDMA_CHANNEL_NUM (0) /* Number of channel */

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
McuType               mcu;
EDmaDrv_ChnStateType *EdmaChnStateArray[EDMA_CHANNELS];
EDmaDrv_ChnStateType  EdmaChnState[EDMA_CHANNELS];

typedef struct _Uart_BufType_
{
    uint8_t  txCnt;                    /* the length of data to be send */
    uint16_t txData[DATA_BUFFER_SIZE]; /* the data to be send */
} Uart_BufType;

static Uart_BufType s_uartBuf;

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief
 * \param[in] none
 * \return none
 */
static void Uart_DataInit(void)
{
    uint8_t i;
    s_uartBuf.txCnt = 32;

    for(i = 0; i < s_uartBuf.txCnt; i++)
    {
        s_uartBuf.txData[i] = 0x37 + i;
    }
}

/*! \brief DMA IRQ handler with the same name in the startup code
 */
void DMA0_Handler(void)
{
    EDmaDrv_IRQHandler(&mcu.edmaDrv, EDMA_CHANNEL_NUM);
}

/*! \brief eDma channel callbacks
 */
void Dma_IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* User code,user can do something after complete done. */
    EDmaDrv_StopChannel(&mcu.edmaDrv, EDMA_CHANNEL_NUM);
}

/*! \brief The clock configure function.
 * \param[in] none
 * \return none
 */
static void Clock_Config(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Setup the SOSC */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);

    /* Setup the SOSC_DIV2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.div    = 1;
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

    /* Enable DMA clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA_MUX, &clockConfig);
}

/*! \brief The uart2 initial function.
 * \param[in] none
 * \return none
 */
static void Uart2_Init(void)
{
    UartDrv_InitCfgType uartInitCfg;

    /* PORT and pins as ALT3 (UART tx rx) */
    /* Uart2 rx */
    PinsDrv_SetMuxModeSel(&mcu.ptd, 17, PINSDRV_MUX_ALT3);
    /* Uart2 tx */
    PinsDrv_SetMuxModeSel(&mcu.pte, 12, PINSDRV_MUX_ALT3);

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate         = 1000000;
    uartInitCfg.basicParameters.overSamplingMode = UARTDRV_OVERSAMPLING_MODE_BY_8;
    uartInitCfg.extendFeatures.dmaEn             = true;
    uartInitCfg.extendParameters.dmaSelection    = UARTDRV_DMA_SELECTION_TX_EN_RX_DIS;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART2, &uartInitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv2, &uartInitCfg);
}

/*! \brief The DMA initial function.
 * \param[in] none
 * \return none
 */
static void Uart_TxDmaInit(void)
{
    static EDmaDrv_LoopTransferConfigType loopTransferConfig;
    static EDmaDrv_TransferConfigType     transferConfig;
    static EDmaDrv_ModuleConfigType       userConfig;
    static EDmaDrv_ChannelConfigType      chnConfig;
    static EDmaDrv_StateType              edmaControllerState;

    EDmaDrv_GetDefaultConfigure(&userConfig);
    EDmaDrv_Configure(&mcu.edmaDrv, &edmaControllerState, &userConfig);

    EDmaDrv_GetDefaultChannelConfigure(&chnConfig);
    chnConfig.chnConfig                 = EDMA_CHANNEL_NUM;
    chnConfig.source                    = EDMA_REQ_UART2_TX;
    chnConfig.enableTrigger             = false;
    chnConfig.callback                  = Dma_IsrCallback;
    chnConfig.channelPriority           = EDMADRV_CHN_PRIORITY_0;
    EdmaChnStateArray[EDMA_CHANNEL_NUM] = &EdmaChnState[EDMA_CHANNEL_NUM];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, EdmaChnStateArray, &chnConfig);

    /* Initiate eDMA Loop Transfer */
    loopTransferConfig.majorLoopIterationCount = s_uartBuf.txCnt;
    transferConfig.srcAddr                     = (uint32_t)&s_uartBuf.txData[0];
    transferConfig.destAddr                    = (uint32_t)(&mcu.uartDrv2.reg->TDR);
    transferConfig.destOffset                  = 0; /* Add offset to destination address after each transfer */
    transferConfig.srcOffset                   = 2; /* Add offset to source address after each transfer */
    transferConfig.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_2B;
    transferConfig.srcModulo                   = EDMADRV_MODULO_OFF;
    transferConfig.destModulo                  = EDMADRV_MODULO_OFF;
    transferConfig.srcLastAddrAdjust           = -(int32_t)(s_uartBuf.txCnt * 2);
    transferConfig.minorByteTransferCount      = 2;    /* Number of bytes that form a minor loop */
    transferConfig.interruptEnable             = true; /* Enable interrupt after major loop completes */
    transferConfig.hardClrDone                 = true;
    loopTransferConfig.srcOffsetEnable         = false;
    loopTransferConfig.dstOffsetEnable         = false;
    loopTransferConfig.minorLoopOffset         = 0;
    loopTransferConfig.minorLoopChnLinkEnable  = false;
    loopTransferConfig.majorLoopChnLinkEnable  = false;
    transferConfig.loopTransferConfig          = &loopTransferConfig;

    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, EDMA_CHANNEL_NUM, &transferConfig);

    /* enable interrupt */
    IrqDrv_EnableIrq(DMA0_IRQn);
}

/*! \brief The main function for the project.
 * \param[in] none
 * \return none
 */
int main(void)
{
    /* MCU init */
    Mcu_Init(&mcu);

    /* Clock config */
    Clock_Config();

    /*UART init */
    Uart2_Init();

    /*Send data init */
    Uart_DataInit();

    /*UART TX DMA init */
    Uart_TxDmaInit();

    /* start DMA transfer */
    EDmaDrv_StartChannel(&mcu.edmaDrv, EDMA_CHANNEL_NUM);

    while(1)
    {
        ;
    }
}
