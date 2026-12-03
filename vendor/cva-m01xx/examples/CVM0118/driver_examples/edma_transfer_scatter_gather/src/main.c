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

/*! \brief Scatter gather of DMA transfer -- Link to new TCD after Major loop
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
#define EDMA_LOOP_TRANSFER_NOF_BYTES    (64U)  /* Sum of bytes to be transferred;  */
#define EDMA_TRANSFER_OFFSET            (4)    /* Offset used to modify the source and/or destination address; */
#define EDMA_MINOR_LOOP_BYTE_COUNT      (4U)   /* Number of bytes to be transferred in a minor loop; */
#define EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS (16U)  /* Number of minor loops that creates a major loop; */

#define EDMA_CHANNEL_NUM_0              (0)    /* Number of channel0; */

#define EDMA_TCD_SUM                    (2)    /* Sum of TCD to be configured; */
#define EDMA_TCD_NUM_0                  (0)    /* Number of TCD0; */
#define EDMA_TCD_NUM_1                  (1)    /* Number of TCD1; */

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
uint32_t              counter = 0;
uint32_t              channel0transferCompleteIteration;
EDmaDrv_ChnStateType *edmaChnStateArray[EDMA_CHANNELS];
EDmaDrv_ChnStateType  edmaChnState[EDMA_CHANNELS];

static EDmaDrv_ScatterGatherListType  sgSrcList[16];
static EDmaDrv_ScatterGatherListType  sgDstList[16];
static EDmaDrv_LoopTransferConfigType sgLoopTransList[16];
static EDmaDrv_SoftwareTcdType        g_STCD[16] __attribute__ ((aligned (32)));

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

/*! \brief eDma channel callback
 */
void DMA_channel0IsrCallback(void *parameter, EDmaDrv_ChnStatusType status)
{
    /* Increment each time the IRQ is executed */
    channel0transferCompleteIteration++;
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
    static const uint8_t                  srcData0[EDMA_LOOP_TRANSFER_NOF_BYTES] = "eDMA channel tcd0 Loop Transfer configuration and transmission";
    static uint8_t                        dstData0[EDMA_LOOP_TRANSFER_NOF_BYTES];
    static const uint8_t                  srcData1[EDMA_LOOP_TRANSFER_NOF_BYTES] = "eDMA channel tcd1 Loop Transfer configuration and transmission";
    static uint8_t                        dstData1[EDMA_LOOP_TRANSFER_NOF_BYTES];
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
    /* Enable the gating */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);

    EDmaDrv_GetDefaultConfigure(&userConfig);
    EDmaDrv_Configure(&mcu.edmaDrv, &edmaControllerState, &userConfig);

    /* Configure channel 0 */
    EDmaDrv_GetDefaultChannelConfigure(&chnConfig);
    chnConfig.chnConfig                   = EDMA_CHANNEL_NUM_0;
    chnConfig.callback                    = DMA_channel0IsrCallback;
    chnConfig.channelPriority             = (EDmaDrv_ChannelPriorityType)EDMA_CHANNEL_NUM_0;
    edmaChnStateArray[EDMA_CHANNEL_NUM_0] = &edmaChnState[EDMA_CHANNEL_NUM_0];
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, edmaChnStateArray, &chnConfig);

    /* Configuration of TCD0 */
    sgSrcList[EDMA_TCD_NUM_0].length  = EDMA_LOOP_TRANSFER_NOF_BYTES;
    sgSrcList[EDMA_TCD_NUM_0].address = (uint32_t)&srcData0[0U];
    sgSrcList[EDMA_TCD_NUM_0].type    = EDMADRV_TRANSFER_MEM2MEM;

    sgDstList[EDMA_TCD_NUM_0].length  = EDMA_LOOP_TRANSFER_NOF_BYTES;
    sgDstList[EDMA_TCD_NUM_0].address = (uint32_t)&dstData0[0U];
    sgDstList[EDMA_TCD_NUM_0].type    = EDMADRV_TRANSFER_MEM2MEM;

    sgLoopTransList[EDMA_TCD_NUM_0].minorLoopChnLinkEnable = false;
    sgLoopTransList[EDMA_TCD_NUM_0].majorLoopChnLinkEnable = false;
    sgLoopTransList[EDMA_TCD_NUM_0].minorLoopChnLinkNumber = 0;
    sgLoopTransList[EDMA_TCD_NUM_0].majorLoopChnLinkNumber = 0;

    /* Configuration of TCD1 */
    sgSrcList[EDMA_TCD_NUM_1].length  = EDMA_LOOP_TRANSFER_NOF_BYTES;
    sgSrcList[EDMA_TCD_NUM_1].address = (uint32_t)&srcData1[0U];
    sgSrcList[EDMA_TCD_NUM_1].type    = EDMADRV_TRANSFER_MEM2MEM;

    sgDstList[EDMA_TCD_NUM_1].length  = EDMA_LOOP_TRANSFER_NOF_BYTES;
    sgDstList[EDMA_TCD_NUM_1].address = (uint32_t)&dstData1[0U];
    sgDstList[EDMA_TCD_NUM_1].type    = EDMADRV_TRANSFER_MEM2MEM;

    sgLoopTransList[EDMA_TCD_NUM_1].minorLoopChnLinkEnable = false;
    sgLoopTransList[EDMA_TCD_NUM_1].majorLoopChnLinkEnable = false;
    sgLoopTransList[EDMA_TCD_NUM_1].minorLoopChnLinkNumber = 0;
    sgLoopTransList[EDMA_TCD_NUM_1].majorLoopChnLinkNumber = 0;

    /* Configure TCD */
    EDmaDrv_ConfigScatterGatherTransfer(&mcu.edmaDrv,
                                        EDMA_CHANNEL_NUM_0,
                                        g_STCD,
                                        EDMADRV_TRANSFER_SIZE_4B,
                                        EDMA_MINOR_LOOP_BYTE_COUNT,
                                        true,
                                        sgSrcList,
                                        sgDstList,
                                        sgLoopTransList,
                                        EDMA_TCD_SUM);

    /* Enable interrupt */
    IrqDrv_EnableIrq(DMA01_IRQn);

    /* Trigger software request for each minor loop */
    for(idx = 0U; idx < EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS; idx++)
    {
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL_NUM_0);
        Delay(EDMA_TIME_DELAY);
    }

    /* Trigger software request for each minor loop */
    for(idx = 0U; idx < EDMA_MAJOR_LOOP_NOF_MINOR_LOOPS; idx++)
    {
        EDmaDrv_TriggerSwRequest(&mcu.edmaDrv, EDMA_CHANNEL_NUM_0);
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
    if(channel0transferCompleteIteration != 2U)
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
