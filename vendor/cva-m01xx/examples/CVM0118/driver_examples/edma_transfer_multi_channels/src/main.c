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

/*! \brief Multi-channel memory-to-memory DMA transfer
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define EDMA_ERROR_IRQS \
    {                   \
        DMA_Error_IRQn  \
    }

#define EDMA_TIME_DELAY                 (1000U)
#define EDMA_LOOP_TRANSFER_NOF_BYTES    (64U) /* Sum of bytes to be transferred;  */
#define EDMA_TRANSFER_OFFSET            (4)   /* Offset used to modify the source and/or destination address; */
#define EDMA_MINOR_LOOP_BYTE_COUNT      (4U)  /* Number of bytes to be transferred in a minor loop; */
#define EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS (16U) /* Number of minor loops that creates a major loop; */

#define EDMA_CHANNEL0_NUM                (0) /* Number of channel0 ; */
#define EDMA_CHANNEL1_NUM                (1) /* Number of channel1 ; */

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
uint32_t              counter = 0;
uint32_t              channel0TransferCompleteIteration;
uint32_t              channel1TransferCompleteIteration;
EDmaDrv_ChnStateType *edmaChnStateArray[EDMA_CHANNELS];
EDmaDrv_ChnStateType  edmaChnState[EDMA_CHANNELS];

/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief DMA IRQ handler with the same name in the startup code
 */
void DMA01_Handler(void)
{
    uint32_t chNInterruptFlag;

    /* Get the interrupt flag bit of dma */
    chNInterruptFlag = EDmaReg_GetChnInterruptFlag(mcu.edmaDrv.edmaReg);

    /* Is it an interrupt of channel 0? */
    if(1 == ((chNInterruptFlag >> 0) & 0x01))
    {
        EDmaDrv_IRQHandler(&mcu.edmaDrv, 0U);
    }

    /* Is it an interrupt of channel 1? */
    if(1 == ((chNInterruptFlag >> 1) & 0x01))
    {
        EDmaDrv_IRQHandler(&mcu.edmaDrv, 1U);
    }
}

/*! \brief DMA IRQ handler with the same name in the startup code
 */
void DMA23_Handler(void)
{
    uint32_t chNInterruptFlag;

    /* Get the interrupt flag bit of dma */
    chNInterruptFlag = EDmaReg_GetChnInterruptFlag(mcu.edmaDrv.edmaReg);

    /* Is it an interrupt of channel 2? */
    if(1 == ((chNInterruptFlag >> 2) & 0x01))
    {
        EDmaDrv_IRQHandler(&mcu.edmaDrv, 2U);
    }

    /* Is it an interrupt of channel 3? */
    if(1 == ((chNInterruptFlag >> 3) & 0x01))
    {
        EDmaDrv_IRQHandler(&mcu.edmaDrv, 3U);
    }
}

/*! \brief eDma channel0 callbacks
 */
void DMA_Channel0IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* Increment each time the IRQ is executed */
    channel0TransferCompleteIteration++;
}

/*! \brief eDma channel1 callbacks
 */
void DMA_Channel1IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* Increment each time the IRQ is executed */
    channel1TransferCompleteIteration++;
}

/*! \brief Compare strings
 */
bool StringCompare(const uint8_t *str0, uint8_t *str1, uint32_t len)
{
    uint32_t cnt = 0U;
    for(cnt = 0U; cnt < len; cnt++)
    {
        if(str0[cnt] != str1[cnt])
        {
            return false;
        }
    }
    return true;
}

/*! \brief Time delay
 */
void Delay(uint32_t delay)
{
    while(delay > 0U)
    {
        delay--;
    }
}

int main(void)
{
    /* Write your local variable definition here */
    static const uint8_t                  srcData0[EDMA_LOOP_TRANSFER_NOF_BYTES] = "eDMA channel 0 Loop Transfer configuration and transmission";
    static uint8_t                        dstData0[EDMA_LOOP_TRANSFER_NOF_BYTES];
    static const uint8_t                  srcData1[EDMA_LOOP_TRANSFER_NOF_BYTES] = "eDMA channel 1 Loop Transfer configuration and transmission";
    static uint8_t                        dstData1[EDMA_LOOP_TRANSFER_NOF_BYTES];
    static EDmaDrv_LoopTransferConfigType loopTransferCh0Config;
    static EDmaDrv_LoopTransferConfigType loopTransferCh1Config;
    static EDmaDrv_TransferConfigType     transferCh0Config;
    static EDmaDrv_TransferConfigType     transferCh1Config;
    static EDmaDrv_ModuleConfigType       userConfig;
    static EDmaDrv_ChannelConfigType      ch0Config;
    static EDmaDrv_ChannelConfigType      ch1Config;
    static EDmaDrv_StateType              edmaControllerState;

    uint32_t idx    = 0U;
    bool     result = false;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Enable the gating and set PLL as DMA&DMAMUX clock source */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);

    EDmaDrv_GetDefaultConfigure(&userConfig);
    EDmaDrv_Configure(&mcu.edmaDrv, &edmaControllerState, &userConfig);

    /* Channel 0 config */
    EDmaDrv_GetDefaultChannelConfigure(&ch0Config);
    ch0Config.chnConfig                  = EDMA_CHANNEL0_NUM;
    ch0Config.callback                   = DMA_Channel0IsrCallback;
    ch0Config.channelPriority            = (EDmaDrv_ChannelPriorityType)EDMA_CHANNEL0_NUM;
    edmaChnStateArray[EDMA_CHANNEL0_NUM] = &edmaChnState[EDMA_CHANNEL0_NUM];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, edmaChnStateArray, &ch0Config);

    /* Initiate eDMA Loop Transfer */
    channel0TransferCompleteIteration             = 0U;
    loopTransferCh0Config.majorLoopIterationCount = EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS;
    transferCh0Config.srcAddr                     = (uint32_t)&srcData0[0U];
    transferCh0Config.destAddr                    = (uint32_t)&dstData0[0U];
    transferCh0Config.destOffset                  = EDMA_TRANSFER_OFFSET; /* Add offset to destination address after each transfer */
    transferCh0Config.srcOffset                   = EDMA_TRANSFER_OFFSET; /* Add offset to source address after each transfer */
    transferCh0Config.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_4B;
    transferCh0Config.srcModulo                   = EDMADRV_MODULO_OFF;
    transferCh0Config.destModulo                  = EDMADRV_MODULO_OFF;
    transferCh0Config.minorByteTransferCount      = EDMA_MINOR_LOOP_BYTE_COUNT; /* Number of bytes that form a minor loop */
    transferCh0Config.loopTransferConfig          = &loopTransferCh0Config;
    transferCh0Config.interruptEnable             = true; /* Enable interrupt after major loop completes */
    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, EDMA_CHANNEL0_NUM, &transferCh0Config);

    /* Channel 1 config */
    EDmaDrv_GetDefaultChannelConfigure(&ch1Config);
    ch1Config.chnConfig                  = EDMA_CHANNEL1_NUM;
    ch1Config.callback                   = DMA_Channel1IsrCallback;
    ch1Config.channelPriority            = (EDmaDrv_ChannelPriorityType)EDMA_CHANNEL1_NUM;
    edmaChnStateArray[EDMA_CHANNEL1_NUM] = &edmaChnState[EDMA_CHANNEL1_NUM];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, edmaChnStateArray, &ch1Config);

    /* Initiate eDMA Loop Transfer */
    channel1TransferCompleteIteration             = 0U;
    loopTransferCh1Config.majorLoopIterationCount = EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS;
    transferCh1Config.srcAddr                     = (uint32_t)&srcData1[0U];
    transferCh1Config.destAddr                    = (uint32_t)&dstData1[0U];
    transferCh1Config.destOffset                  = EDMA_TRANSFER_OFFSET; /* Add offset to destination address after each transfer */
    transferCh1Config.srcOffset                   = EDMA_TRANSFER_OFFSET; /* Add offset to source address after each transfer */
    transferCh1Config.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_4B;
    transferCh1Config.srcModulo                   = EDMADRV_MODULO_OFF;
    transferCh1Config.destModulo                  = EDMADRV_MODULO_OFF;
    transferCh1Config.minorByteTransferCount      = EDMA_MINOR_LOOP_BYTE_COUNT; /* Number of bytes that form a minor loop */
    transferCh1Config.loopTransferConfig          = &loopTransferCh1Config;
    transferCh1Config.interruptEnable             = true; /* Enable interrupt after major loop completes */
    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, EDMA_CHANNEL1_NUM, &transferCh1Config);
    /* enable interrupt */
    IrqDrv_EnableIrq(DMA01_IRQn);

    /* Trigger software request for each minor loop */
    for(idx = 0U; idx < EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS; idx++)
    {
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL0_NUM);
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL1_NUM);
        Delay(EDMA_TIME_DELAY);
    }

    /* Check the channel0 transferred string */
    result = StringCompare(srcData0, dstData0, EDMA_LOOP_TRANSFER_NOF_BYTES);
    if(result != true)
    {
        ;
    }

    /* Check the channel1 transferred string */
    result = StringCompare(srcData1, dstData1, EDMA_LOOP_TRANSFER_NOF_BYTES);
    if(result != true)
    {
        ;
    }

    /* Check that major loop interrupt triggered only once */
    /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Medium ] "Still keep this if statment." */
    if(channel0TransferCompleteIteration != 1U)
    {
        ;
    }
    /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Medium ] "Still keep this if statment." */

    /* Check that major loop interrupt triggered only once */
    /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Medium ] "Still keep this if statment." */
    if(channel1TransferCompleteIteration != 1U)
    {
        ;
    }
    /* polyspace-end DEFECT:USELESS_IF [ Not a defect: Medium ] "Still keep this if statment." */

    /* forever loop */
    for(;;)
    {
        counter++;
    }
}
