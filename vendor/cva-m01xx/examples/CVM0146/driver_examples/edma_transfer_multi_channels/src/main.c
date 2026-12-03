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

/*! \brief Multi-channels memory-to-memory DMA transfer
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define EDMA_CHN_IRQS                                                                                                                                                                        \
    {                                                                                                                                                                                        \
        DMA0_IRQn, DMA1_IRQn, DMA2_IRQn, DMA3_IRQn, DMA4_IRQn, DMA5_IRQn, DMA6_IRQn, DMA7_IRQn, DMA8_IRQn, DMA9_IRQn, DMA10_IRQn, DMA11_IRQn, DMA12_IRQn, DMA13_IRQn, DMA14_IRQn, DMA15_IRQn \
    }
#define EDMA_ERROR_IRQS \
    {                   \
        DMA_Error_IRQn  \
    }

#define EDMA_TIME_DELAY                 (1000U)
#define EDMA_LOOP_TRANSFER_NOF_BYTES    (64U) /* Sum of bytes to be transferred;  */
#define EDMA_TRANSFER_OFFSET            (4)   /* Offset used to modify the source and/or destination address; */
#define EDMA_MINOR_LOOP_BYTE_COUNT      (4U)  /* Number of bytes to be transferred in a minor loop; */
#define EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS (16U) /* Number of minor loops that creates a major loop; */

#define EDMA_CHANNEL_NUM_0              (0) /* Number of channel0; */
#define EDMA_CHANNEL_NUM_1              (1) /* Number of channel1; */

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
uint32_t              counter = 0;
uint32_t              channel0transferCompleteIteration;
uint32_t              channel1transferCompleteIteration;
EDmaDrv_ChnStateType *edmaChnStateArray[EDMA_CHANNELS];
EDmaDrv_ChnStateType  edmaChnState[EDMA_CHANNELS];
/*! \brief Array of default DMA channel interrupt handlers. */
static const IRQn_Type edmaIrqId[EDMA_CHANNELS_INTERRUPT_LINES] = EDMA_CHN_IRQS;

/* Instance of MCU */
McuType mcu;

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*! \brief DMA IRQ handler with the same name in the startup code
 */
void DMA0_Handler(void)
{
    EDmaDrv_IRQHandler(&mcu.edmaDrv, 0U);
}

void DMA1_Handler(void)
{
    EDmaDrv_IRQHandler(&mcu.edmaDrv, 1U);
}

/*! \brief eDma channel callback
 */
void DMA_channel0IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* Increment each time the IRQ is executed */
    channel0transferCompleteIteration++;
}

void DMA_channel1IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* Increment each time the IRQ is executed */
    channel1transferCompleteIteration++;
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
    static EDmaDrv_LoopTransferConfigType loopTransferConfig;
    static EDmaDrv_TransferConfigType     transferConfig;
    static EDmaDrv_ModuleConfigType       userConfig;
    static EDmaDrv_ChannelConfigType      chnConfig;
    static EDmaDrv_StateType              edmaControllerState;

    uint32_t idx     = 0U;
    bool     result0 = false;
    bool     result1 = false;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;
    /* Setup the Pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

    /* Enable the gating and set PLL as DMA&DMAMUX clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 8;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA_MUX, &clockConfig);

    EDmaDrv_GetDefaultConfigure(&userConfig);
    EDmaDrv_Configure(&mcu.edmaDrv, &edmaControllerState, &userConfig);

    /* channel 0 config */
    EDmaDrv_GetDefaultChannelConfigure(&chnConfig);
    chnConfig.chnConfig                 = EDMA_CHANNEL_NUM_0;
    chnConfig.callback                  = DMA_channel0IsrCallback;
    chnConfig.channelPriority           = (EDmaDrv_ChannelPriorityType)EDMA_CHANNEL_NUM_0;
    edmaChnStateArray[EDMA_CHANNEL_NUM_0] = &edmaChnState[EDMA_CHANNEL_NUM_0];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, edmaChnStateArray, &chnConfig);

    /* Initiate eDMA Loop Transfer */
    channel0transferCompleteIteration          = 0U;
    loopTransferConfig.majorLoopIterationCount = EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS;
    transferConfig.srcAddr                     = (uint32_t)&srcData0[0U];
    transferConfig.destAddr                    = (uint32_t)&dstData0[0U];
    transferConfig.destOffset                  = EDMA_TRANSFER_OFFSET; /* Add offset to destination address after each transfer */
    transferConfig.srcOffset                   = EDMA_TRANSFER_OFFSET; /* Add offset to source address after each transfer */
    transferConfig.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_4B;
    transferConfig.srcModulo                   = EDMADRV_MODULO_OFF;
    transferConfig.destModulo                  = EDMADRV_MODULO_OFF;
    transferConfig.minorByteTransferCount      = EDMA_MINOR_LOOP_BYTE_COUNT; /* Number of bytes that form a minor loop */
    transferConfig.loopTransferConfig          = &loopTransferConfig;
    transferConfig.interruptEnable             = true; /* Enable interrupt after major loop completes */
    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, EDMA_CHANNEL_NUM_0, &transferConfig);
    /* enable interrupt */
    IrqDrv_EnableIrq(edmaIrqId[EDMA_CHANNEL_NUM_0]);

    /* channel 1 config */
    EDmaDrv_GetDefaultChannelConfigure(&chnConfig);
    chnConfig.chnConfig                 = EDMA_CHANNEL_NUM_1;
    chnConfig.callback                  = DMA_channel1IsrCallback;
    chnConfig.channelPriority           = (EDmaDrv_ChannelPriorityType)EDMA_CHANNEL_NUM_1;
    edmaChnStateArray[EDMA_CHANNEL_NUM_1] = &edmaChnState[EDMA_CHANNEL_NUM_1];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, edmaChnStateArray, &chnConfig);

    /* Initiate eDMA Loop Transfer */
    channel1transferCompleteIteration          = 0U;
    loopTransferConfig.majorLoopIterationCount = EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS;
    transferConfig.srcAddr                     = (uint32_t)&srcData1[0U];
    transferConfig.destAddr                    = (uint32_t)&dstData1[0U];
    transferConfig.destOffset                  = EDMA_TRANSFER_OFFSET; /* Add offset to destination address after each transfer */
    transferConfig.srcOffset                   = EDMA_TRANSFER_OFFSET; /* Add offset to source address after each transfer */
    transferConfig.srcDestTransferSize         = EDMADRV_TRANSFER_SIZE_4B;
    transferConfig.srcModulo                   = EDMADRV_MODULO_OFF;
    transferConfig.destModulo                  = EDMADRV_MODULO_OFF;
    transferConfig.minorByteTransferCount      = EDMA_MINOR_LOOP_BYTE_COUNT; /* Number of bytes that form a minor loop */
    transferConfig.loopTransferConfig          = &loopTransferConfig;
    transferConfig.interruptEnable             = true; /* Enable interrupt after major loop completes */
    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, EDMA_CHANNEL_NUM_1, &transferConfig);
    /* enable interrupt */
    IrqDrv_EnableIrq(edmaIrqId[EDMA_CHANNEL_NUM_1]);

    /* Trigger software request for each minor loop */
    for(idx = 0U; idx < EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS; idx++)
    {
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL_NUM_0);
        Delay(EDMA_TIME_DELAY);
    }

    for(idx = 0U; idx < EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS; idx++)
    {
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL_NUM_1);
        Delay(EDMA_TIME_DELAY);
    }

    /* Check the transferred string */
    result0 = StringCompare(srcData0, dstData0, EDMA_LOOP_TRANSFER_NOF_BYTES);
    if(result0 != true)
    {
        ;
    }

    result1 = StringCompare(srcData1, dstData1, EDMA_LOOP_TRANSFER_NOF_BYTES);
    if(result1 != true)
    {
        ;
    }

    /* Check that major loop interrupt triggered only once */
    /* polyspace-begin DEFECT:USELESS_IF [ Not a defect: Medium ] "Still keep this if statment." */
    if(channel0transferCompleteIteration != 1U)
    {
        ;
    }

    if(channel1transferCompleteIteration != 1U)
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
