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

/*! \brief Uses PDB to trigger an ADC conversion sequence(0~7)
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include "mcu.h"


/*******************************************************************************
 * the defines
 ******************************************************************************/

#define DMA_CHANNEL                 (0)
#define ADC_DEMO_LAST_CHANNLE       (7u)
#define ADC_DEMO_CHANNLE_NUMBER     (8u)
#define DMA_ENABLE                  (true)
/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

volatile uint32_t counter                              = 0;
volatile uint32_t adcRawValue[ADC_DEMO_CHANNLE_NUMBER] = {0,};
/* Instance of MCU */
McuType mcu;

EDmaDrv_StateType     dmaController_State;
EDmaDrv_ChnStateType *pEdmaChnState[16]; /* Runtime state structure for the eDMA driver */
EDmaDrv_ChnStateType  edmaChnState[16];

/*******************************************************************************
 * the functions
 ******************************************************************************/

#if !DMA_ENABLE
void ADC_Handler()
{
    for(uint8_t i=0;i<=ADC_DEMO_LAST_CHANNLE;i++){
        adcRawValue[i] = AdcDrv_GetRn(&mcu.adcDrv, i);
    }
}
#endif

int main(void)
{
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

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

    /* Enable the clock for PDB */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PDB, &clockConfig);

    /* Configure PORT */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 0, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 1, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 2, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 3, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 4, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 6, PINSDRV_PIN_DISABLED);
    PinsDrv_SetMuxModeSel(&mcu.ptb, 7, PINSDRV_PIN_DISABLED);

#if DMA_ENABLE
    /* Enable the clock for DMAMUX */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);

    /* Configure EDMA module  */
    pEdmaChnState[0] = &edmaChnState[0];

    EDmaDrv_ModuleConfigType edmaCfg;
    EDmaDrv_GetDefaultConfigure(&edmaCfg);
    EDmaDrv_Configure(&mcu.edmaDrv, &dmaController_State, &edmaCfg);

    EDmaDrv_ChannelConfigType edmaChannelCfg;
    EDmaDrv_GetDefaultChannelConfigure(&edmaChannelCfg);
    edmaChannelCfg.chnConfig       = DMA_CHANNEL;
    edmaChannelCfg.source          = EDMA_REQ_ADC0;
    edmaChannelCfg.channelPriority = EDMADRV_CHN_PRIORITY_0;
    EDmaDrv_ConfigureChannel(&mcu.edmaDrv, pEdmaChnState, &edmaChannelCfg);

    EDmaDrv_TransferConfigType     edmaTransferCfg;
    EDmaDrv_LoopTransferConfigType edmaLoopCfg;

    edmaLoopCfg.majorLoopIterationCount = 8;
    edmaLoopCfg.srcOffsetEnable         = true;
    edmaLoopCfg.dstOffsetEnable         = true;
    edmaLoopCfg.minorLoopOffset         = 0;
    edmaLoopCfg.minorLoopChnLinkEnable  = false;
    edmaLoopCfg.minorLoopChnLinkNumber  = 0;
    edmaLoopCfg.majorLoopChnLinkEnable  = false;
    edmaLoopCfg.majorLoopChnLinkNumber  = 0;

    edmaTransferCfg.srcAddr                   = (uint32_t)&mcu.adcDrv.adcReg->R[0];
    edmaTransferCfg.destAddr                  = (uint32_t)&adcRawValue[0];
    edmaTransferCfg.srcDestTransferSize       = EDMADRV_TRANSFER_SIZE_4B;
    edmaTransferCfg.srcOffset                 = 4;
    edmaTransferCfg.destOffset                = 4;
    edmaTransferCfg.srcLastAddrAdjust         = -32;
    edmaTransferCfg.destLastAddrAdjust        = -32;
    edmaTransferCfg.srcModulo                 = EDMADRV_MODULO_OFF;
    edmaTransferCfg.destModulo                = EDMADRV_MODULO_OFF;
    edmaTransferCfg.minorByteTransferCount    = 4;
    edmaTransferCfg.scatterGatherEnable       = false;
    edmaTransferCfg.scatterGatherNextDescAddr = false;
    edmaTransferCfg.interruptEnable           = false;
    edmaTransferCfg.hardClrDone               = true;
    edmaTransferCfg.loopTransferConfig        = &edmaLoopCfg;

    EDmaDrv_ConfigLoopTransfer(&mcu.edmaDrv, DMA_CHANNEL, &edmaTransferCfg);

    EDmaDrv_StartChannel(&mcu.edmaDrv, DMA_CHANNEL);
#endif
    /* Configure ADC module */
    AdcDrv_ConfigType adcCfg;
    AdcDrv_GetDefaultConfig(&adcCfg);
    adcCfg.conversionMode                          = ADCDRV_CONVERSION_8BIT;        /* Selects the ADC resolution to 8-bit conversion */
    adcCfg.trgSrcCfg.hwTrgSrc                      = ADCDRV_HW_TRGSRC_PDB;          /* Use PDB output for trigger source */
    adcCfg.trgSrcCfg.pretrgSrc                     = ADCDRV_PRETRG_PDB_PRETRIGGER;  /* Use PDB Pre-Trigger for ADC Pre-Trigger sources */
    adcCfg.avgEnable                               = true;                          /* Enable hardware average function */
    adcCfg.avgSamplesSel                           = ADCDRV_AVERAGE_32;             /* Select 32 samples average */
    adcCfg.continuousMode                          = ADCDRV_ONESHOT;                /* Select one-shot mode */
#if DMA_ENABLE
    adcCfg.dmaEn                                   = true;
#else
    adcCfg.chnCfg[ADC_DEMO_LAST_CHANNLE].intEnable = true;                          /* Last channel enable interrupt */
    /* Enable ADC interrupts */
    IrqDrv_EnableIrq(ADC_IRQn);
#endif
    AdcDrv_Configure(&mcu.adcDrv, &adcCfg);

    /* Configure PDB module */
    uint32_t pdbFreq;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_PDB, &pdbFreq);

    PdbDrv_ConfigType pdbCfg;
    PdbDrv_GetDefaultConfig(&pdbCfg);
    pdbCfg.trgInSel                                = PDBDRV_TRGSEL_TRGGER_SOFTWARE; /* Use software trigger source */
    pdbCfg.cMode                                   = PDBDRV_CONT_CONTINUOUS;        /* PDB operation in One-Shot mode */
    pdbCfg.prescalerFactor                         = PDBDRV_PRESCALER_128MULT;      /* Counting uses the peripheral clock divided by MULT (the multiplication factor) */
    pdbCfg.mult                                    = PDBDRV_MULT_FACTOR_40;         /* Multiplication factor is 40 */
    pdbCfg.preTrgCfg.mode[0][0]                    = PDBDRV_PRETRG_DELAY_MODE;      /* The first Pre-Trigger channel start with bypassed mode */
    pdbCfg.preTrgCfg.mode[0][1]                    = PDBDRV_PRETRG_BB_MODE;         /* The others use Back-to-Back operation */
    pdbCfg.preTrgCfg.mode[0][2]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.preTrgCfg.mode[0][3]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.preTrgCfg.mode[0][4]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.preTrgCfg.mode[0][5]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.preTrgCfg.mode[0][6]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.preTrgCfg.mode[0][7]                    = PDBDRV_PRETRG_BB_MODE;
    pdbCfg.dlyCfg.modCnt                           = 1*pdbFreq / 128 / 40;          /* Periodic triggering PDB in 1s*/
    pdbCfg.dlyCfg.dlyCnt[0][0]                     = 0;                             /* first channel don't need delay time*/
    PdbDrv_Configure(&mcu.pdbDrv, &pdbCfg);

    /* Enable PDB */
    PdbDrv_EnablePdb(&mcu.pdbDrv);

    /* Trigger PDB*/
    PdbDrv_SwtrigCmd(&mcu.pdbDrv);

    /* forever loop */
    for(;;)
    {
        counter++;
    }
}
