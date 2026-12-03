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

/*! \brief  Example shows how to use SPI to transfer data. SPI0 as master. Use software chip selection.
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

static uint32_t masterTxBuff[SPIDRV_TX_FIFO_SIZE];
static uint32_t masterRxBuff[SPIDRV_RX_FIFO_IN_WORD_SIZE];

/*******************************************************************************
 * the functions
 ******************************************************************************/

static void Delay(volatile uint32_t count)
{
    while(count--)
    {
        ;
    }
}

void SPI0_Handler(void)
{
    if(SpiDrv_GetStatus(&mcu.spiDrv0, SPIDRV_STATUS_RX_DATA) == true && SpiDrv_GetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA) == true)
    {
        spi0IrqCnt++;
        uint8_t len = SpiDrv_AsyncReceive(&mcu.spiDrv0, (void *)masterRxBuff, true);
    }
}

void SPI0_PortInit(void)
{
    /* Enable strength and slew rate if baudrate is above 10Mbps */
    /* SPI0 CS0 */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 5, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptb, 5, 1);

    PinsDrv_WritePin(&mcu.ptb, 5, 1);

    /* SPI0 CS1 */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 6, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptb, 6, 1);

    PinsDrv_WritePin(&mcu.ptb, 6, 1);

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

    const uint8_t frameNum = 1;

    SpiDrv_InitCfgType masterCfg;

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

    SpiDrv_GetDefaultConfig(&masterCfg);
    masterCfg.basicParameters.isMasterNode = true;
    masterCfg.basicParameters.baudRate     = 1000000ul;

    while(ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SPI0, &masterCfg.basicParameters.busClockFreq) == false)
    {
        ;
    }

    SpiDrv_SetConfig(&mcu.spiDrv0, &masterCfg);

    SpiDrv_SetRxFifoWaterMask(&mcu.spiDrv0, frameNum - 1);
    SpiDrv_SetIsrConfig(&mcu.spiDrv0, SPIDRV_ISR_SRC_RX_DATA, true);

    /* Enable the SPI interrupts */
    IrqDrv_EnableIrq(SPI0_IRQn);

    /* forever loop */
    for(;;)
    {
        spi0IrqCnt = 0;

        memset((void *)masterTxBuff, 0x5A, SPIDRV_TX_FIFO_SIZE * sizeof(uint32_t));
        memset((void *)masterRxBuff, 0xFF, SPIDRV_RX_FIFO_IN_WORD_SIZE * sizeof(uint32_t));

        /* Enable PCS0 */
        PinsDrv_WritePin(&mcu.ptb, 5, 0);
        /* Wait for the slave data to be prepared */
        Delay(0x1FF);

        SpiDrv_AsyncContinueFrameTransfer(&mcu.spiDrv0,
                                          frameNum,
                                          (void *)masterTxBuff,
                                          SPIDRV_FRAME_SIZE_BIT_TYPE_WORD);

        while(spi0IrqCnt == 0)
        {
            ;
        }

        /* Disable PCS0 */
        PinsDrv_WritePin(&mcu.ptb, 5, 1);

        Delay(0xFFF);

        /* Enable PCS1 */
        PinsDrv_WritePin(&mcu.ptb, 6, 0);
        /* Wait for the slave data to be prepared */
        Delay(0x1FF);

        SpiDrv_AsyncContinueFrameTransfer(&mcu.spiDrv0,
                                          frameNum,
                                          (void *)masterTxBuff,
                                          SPIDRV_FRAME_SIZE_BIT_TYPE_WORD);

        while(spi0IrqCnt == 1)
        {
            ;
        }

        /* Disable PCS1 */
        PinsDrv_WritePin(&mcu.ptb, 6, 1);

        Delay(0xFFFFF);
    }
}
