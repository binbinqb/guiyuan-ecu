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

/*! \brief  Example shows how to use multiple slave SPI to transfer data. SPI0 as slave.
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

/* ******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

static volatile uint32_t spi0IrqCnt = 0;
static volatile uint32_t portIrqCnt = 0;

static uint32_t slaveTxBuff[SPIDRV_TX_FIFO_SIZE];
static uint32_t slaveRxBuff[SPIDRV_RX_FIFO_IN_WORD_SIZE];

/*******************************************************************************
 * the functions
 ******************************************************************************/
void SPI0_Handler(void)
{
    if(SpiDrv_GetStatus(&mcu.spiDrv0, SPIDRV_STATUS_RX_DATA) == true && SpiDrv_GetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA) == true)
    {
        spi0IrqCnt++;
        uint8_t len = SpiDrv_AsyncReceive(&mcu.spiDrv0, (void *)slaveRxBuff, true);
    }
}

void PORTB_Handler(void)
{
    portIrqCnt++;
    /* ! ! !  Be sure to write the data before SCK arrives */
    SpiDrv_AsyncSingleFrameTransfer(&mcu.spiDrv0, slaveTxBuff[0], SPIDRV_FRAME_SIZE_BIT_TYPE_WORD);
    PinsDrv_ClearPinIntFlagCmd(&mcu.ptb, 5);
}

void SPI0_PortInit(void)
{
    /* Enable strength and slew rate if baudrate is above 10Mbps */
    /* SPI0 CS */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_MUX_ALT4);

    PinsDrv_SetPinIntSel(&mcu.ptb, 5, PINSDRV_INT_FALLING_EDGE);
    IrqDrv_EnableIrq(PORTB_IRQn);

    /* SPI0 CLK */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 2, PINSDRV_MUX_ALT3);

    /* SPI0 SIN */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 3, PINSDRV_MUX_ALT3);

    /* SPI0 SOUT */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 4, PINSDRV_MUX_ALT3);
}

int main(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    SpiDrv_InitCfgType slaveCfg;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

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

    SPI0_PortInit();

    SpiDrv_GetDefaultConfig(&slaveCfg);
    slaveCfg.basicParameters.isMasterNode = false;
    /*  ! ! !  It must be in tristate when idle */
    slaveCfg.extendParameters.outCfg = SPIDRV_OUTCFG_IN_TRISTATE;

    SpiDrv_SetConfig(&mcu.spiDrv0, &slaveCfg);

    SpiDrv_SetRxFifoWaterMask(&mcu.spiDrv0, 0);
    SpiDrv_SetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA, true);

    /* Enable the SPI interrupts */
    IrqDrv_EnableIrq(SPI0_IRQn);

    memset((void *)slaveTxBuff, 0xA5, SPIDRV_TX_FIFO_SIZE * sizeof(uint32_t));
    memset((void *)slaveRxBuff, 0xFF, SPIDRV_RX_FIFO_IN_WORD_SIZE * sizeof(uint32_t));

    /* forever loop */
    for(;;)
    {
        ;
    }
}
