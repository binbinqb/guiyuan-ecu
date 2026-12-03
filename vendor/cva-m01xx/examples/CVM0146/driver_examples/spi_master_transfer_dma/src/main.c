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

/*! \brief  Example shows how to use SPI to transfer data in DMA mode. SPI0 as master.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/* ******************************************************************************
 * the typedefs
 ******************************************************************************/
McuType mcu;

#define DATA_BUFFER_SIZE (16u)
#define EDMA_CHANNEL_NUM (0) /* Number of channel */

EDmaDrv_ChnStateType *EdmaChnStateArray[EDMA_CHANNELS];
EDmaDrv_ChnStateType  EdmaChnState[EDMA_CHANNELS];

typedef struct _Spi_BufType_
{
    uint32_t txCnt;                    /* the length of data to be send */
    uint32_t txData[DATA_BUFFER_SIZE]; /* the data to be send */
    uint32_t rxCnt;                    /* the length of data received*/
    uint32_t rxData[DATA_BUFFER_SIZE]; /* the data received */
} Spi_BufType;

static Spi_BufType s_spiBuf;

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief data initial
 * \param[in] none
 * \return none
 */
static void Spi_DataInit(void)
{
    uint8_t i;
    s_spiBuf.txCnt = DATA_BUFFER_SIZE;
    s_spiBuf.rxCnt = 0;

    for(i = 0; i < s_spiBuf.txCnt; i++)
    {
        s_spiBuf.txData[i] = 0x37 + i;
        s_spiBuf.rxData[i] = 0;
    }
}
/*! \brief spi rx isr
 * \param[in] none
 * \return none
 */
void SPI0_Handler(void)
{
    uint32_t rxReceived = 0;
    if(SpiDrv_GetStatus(&mcu.spiDrv0, SPIDRV_STATUS_RX_DATA) == true && SpiDrv_GetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA) == true)
    {
        SpiDrv_AsyncReceive(&mcu.spiDrv0, (void *)&rxReceived, true);
        s_spiBuf.rxData[s_spiBuf.rxCnt++] = rxReceived;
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

/*! \brief clock configure
 */
static void Clock_Config(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;
    /* Setup the FIRC div2 clock */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_FIRC_DIV2, &clockConfig);

    /* Setup the SPI clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_FIRC_DIV2;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SPI0, &clockConfig);

    /* Enable GPIO clock  */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);

    /* Enable DMA clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA_MUX, &clockConfig);
}

/*! \brief spi port initial
 */
static void Spi0_PortInit(void)
{
    /* Enable strength and slew rate if baudrate is above 10Mbps */
    /* SPI0 CS */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_MUX_ALT4);

    /* SPI0 CLK */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 2, PINSDRV_MUX_ALT3);

    /* SPI0 SIN */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 3, PINSDRV_MUX_ALT3);

    /* SPI0 SOUT */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 4, PINSDRV_MUX_ALT3);
}

/*! \brief spi initial
 */
static void Spi0_Init(void)
{
    SpiDrv_InitCfgType spiInitCfg;

    Spi0_PortInit();

    SpiDrv_GetDefaultConfig(&spiInitCfg);

    spiInitCfg.basicParameters.isMasterNode = true;
    spiInitCfg.basicParameters.baudRate     = 100ul;
    spiInitCfg.basicParameters.frameBitSize = 32;
    spiInitCfg.extendFeatures.dmaTxEn       = true;

    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SPI0, &spiInitCfg.basicParameters.busClockFreq);

    SpiDrv_SetConfig(&mcu.spiDrv0, &spiInitCfg);

    SpiDrv_SetRxFifoWaterMask(&mcu.spiDrv0, 0);
    SpiDrv_SetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA, true);

    /* Enable the SPI interrupts */
    IrqDrv_EnableIrq(SPI0_IRQn);
}
/*! \brief spi tx dma initial
 */

static void Spi_TxDmaInit(void)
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
    chnConfig.source                    = EDMA_REQ_SPI0_TX;
    chnConfig.enableTrigger             = false;
    chnConfig.callback                  = Dma_IsrCallback;
    chnConfig.channelPriority           = EDMADRV_CHN_PRIORITY_0;
    EdmaChnStateArray[EDMA_CHANNEL_NUM] = &EdmaChnState[EDMA_CHANNEL_NUM];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, EdmaChnStateArray, &chnConfig);

    /* Initiate eDMA Loop Transfer */
    loopTransferConfig.majorLoopIterationCount = s_spiBuf.txCnt;
    transferConfig.srcAddr                     = (uint32_t)&s_spiBuf.txData[0];
    transferConfig.destAddr                    = (uint32_t)(&mcu.spiDrv0.reg->TDR);
    transferConfig.destOffset                  = 0; /* Add offset to destination address after each transfer */
    transferConfig.srcOffset                   = 4; /* Add offset to source address after each transfer */
    transferConfig.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_4B;
    transferConfig.srcModulo                   = EDMADRV_MODULO_OFF;
    transferConfig.destModulo                  = EDMADRV_MODULO_OFF;
    transferConfig.srcLastAddrAdjust           = -(int32_t)(s_spiBuf.txCnt * 4);
    transferConfig.minorByteTransferCount      = 4;    /* Number of bytes that form a minor loop */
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
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Clock config */
    Clock_Config();

    /*Send data init */
    Spi_DataInit();

    /* SPI config */
    Spi0_Init();

    /* SPI DMA config */
    Spi_TxDmaInit();

    /* start DMA transfer */
    EDmaDrv_StartChannel(&mcu.edmaDrv, EDMA_CHANNEL_NUM);

    /* forever loop */
    for(;;)
    {
    }
}
