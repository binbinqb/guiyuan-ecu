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

/*! \brief  this example is to show how to use the iic communicate between master with slave node by
 * using interrupt mode to read data and write data to master
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include <stdint.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define I2C_DEMO_DATA_BUFFER_SIZE (32u)
#define ALTFUNCIDX                (0)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

typedef struct
{
    bool    writeRequest;
    bool    readRequest;
    uint8_t writeCnt;  /* the current transmitted data index in tx buffer */
    uint8_t writeNums; /* the total bytes numbers to be transmit */
    uint8_t readCnt;   /* the current received data to filled in rx buffer */
    uint8_t readNums;  /* the total received numbers */
    uint8_t writeData[I2C_DEMO_DATA_BUFFER_SIZE];
    uint8_t readData[I2C_DEMO_DATA_BUFFER_SIZE];
} I2cDemo_TxRxInfoType;

/*******************************************************************************
 * the globals
 ******************************************************************************/
I2cDrv_InitCfgType g_I2cDemo_InitCfg = {
    .basicParameters = {
                        .busClockFreq  = 48000000ul,
                        .sclFreq       = 20000,
                        .addressMode   = I2CDRV_ADDR_MODE_7BIT,
                        .nodeMode      = I2CDRV_NODE_MODE_AS_SLAVE,
                        .ownAddress    = 0x75,
                        .targetAddress = 0x28,
                        .restartBitEn  = false,
                        .speedMode     = I2CDRV_SPEED_MODE_STANDARD_100KBIT},

    .extendFeatures = {

                        .dmaRxEn             = false,
                        .dmaTxEn             = false,
                        .ackForGeneralCallEn = false,
                        .specialCmdEn        = false},

    .extendParameters = {

                        .dataSetUpTime_ns            = 100,
                        .dmaRxDataLevel              = 0,
                        .dmaTxDataLevel              = 0,
                        .slaveDetectStopBitCondition = I2CDRV_SLAVE_DETECT_STOPBIT_CONDITION_IN_ADDR_MATCH,
                        .specialCmdType              = I2CDRV_SPECIAL_CMD_GENERAL_CALL,
                        .txEmptyCtrl                 = I2CDRV_TX_EMPTY_AT_TXFIFO_LESSTHAN_TXTL,
                        .spikeSuppressionTime_ns     = 50,
                        .txHoldTime_ns               = 100,
                        .rxHoldTime_ns               = 2},
};

/* Instance of MCU */
McuType              mcu;
I2cDemo_TxRxInfoType i2cDemo_TxRxInfo;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void I2cDemo_SlaveRxIsrRoutine(void)
{
    if((I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL) == true) && (I2cDrv_GetInterruptIsEnabled(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL) == true))
    {
        if(i2cDemo_TxRxInfo.readNums > 0u)
        {
            uint8_t tRxFifoCnt = 0, i = 0;

            tRxFifoCnt = I2cDrv_GetRxFifoLevel(&mcu.i2cDrv0);

            for(i = 0; i < tRxFifoCnt; i++)
            {
                i2cDemo_TxRxInfo.readData[i2cDemo_TxRxInfo.readCnt] = I2cReg_GetData(mcu.i2cDrv0.reg);
                i2cDemo_TxRxInfo.readCnt++;
                if(i2cDemo_TxRxInfo.readCnt >= I2C_DEMO_DATA_BUFFER_SIZE)
                {
                    i2cDemo_TxRxInfo.readCnt = 0;
                }
            }

            if(i2cDemo_TxRxInfo.readCnt >= i2cDemo_TxRxInfo.readNums)
            {
                i2cDemo_TxRxInfo.readCnt = 0;
            }
        }
    }
}

void I2cDemo_SlaveResponsIsrRoutine(void)
{
    if((I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RD_REQ) == true) && (I2cDrv_GetInterruptIsEnabled(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RD_REQ) == true))
    {
        uint8_t i = 0;

        I2cDrv_ClrInterruptFlag(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RD_REQ);
        i2cDemo_TxRxInfo.writeCnt = 0;

        for(i = 0; i < I2C_DEMO_DATA_BUFFER_SIZE; i++)
        {
            i2cDemo_TxRxInfo.writeData[i]++;
        }

        if(i2cDemo_TxRxInfo.writeNums > 0u)
        {
            bool tRtn = I2cDrv_RequestWriteData(&mcu.i2cDrv0, i2cDemo_TxRxInfo.writeData, i2cDemo_TxRxInfo.writeNums);

            if(tRtn == true)
            {
                i2cDemo_TxRxInfo.writeCnt = i2cDemo_TxRxInfo.writeNums;
                I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, true);
            }
        }
    }
    if((I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY) == true) && (I2cDrv_GetInterruptIsEnabled(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY) == true))
    {
        if(i2cDemo_TxRxInfo.writeNums > 0u)
        {
            if(i2cDemo_TxRxInfo.writeCnt >= i2cDemo_TxRxInfo.writeNums)
            {
                i2cDemo_TxRxInfo.writeCnt = 0;

                /* Disable TX Empty interrupt */
                I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, false);
            }
        }
        else
        {
            /* Disable TX Empty interrupt */
            I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, false);
            i2cDemo_TxRxInfo.writeNums = 0;
        }
    }
}

void I2cDemo_SlaveResponseIsrRequest(void)
{
    if(i2cDemo_TxRxInfo.writeRequest == true)
    {
        uint8_t i = 0;

        i2cDemo_TxRxInfo.writeRequest = false;

        for(i = 0; i < I2C_DEMO_DATA_BUFFER_SIZE; i++)
        {
            i2cDemo_TxRxInfo.writeData[i]++;
        }

        i2cDemo_TxRxInfo.writeCnt  = 0;
        i2cDemo_TxRxInfo.writeNums = 12;
        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RD_REQ, true);
    }
}

void I2cDemo_SlaveRxIsrRequest(void)
{
    if(i2cDemo_TxRxInfo.readRequest == true)
    {
        uint8_t i = 0;

        i2cDemo_TxRxInfo.readRequest = false;

        for(i = 0; i < I2C_DEMO_DATA_BUFFER_SIZE; i++)
        {
            i2cDemo_TxRxInfo.readData[i] = 0;
        }

        i2cDemo_TxRxInfo.readCnt  = 0;
        i2cDemo_TxRxInfo.readNums = 12;

        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL, false);

        /* Notice: 0: RX one byte generate rx full interrupt */
        I2cDrv_SetRxFifoThreshold(&mcu.i2cDrv0, i2cDemo_TxRxInfo.readNums - 1u);

        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL, true);
    }
}

void I2C_Handler(void)
{
    I2cDemo_SlaveRxIsrRoutine();
    I2cDemo_SlaveResponsIsrRoutine();
}

void I2c0_IoOption1(void)
{
    /* i2c sda */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 6, PINSDRV_MUX_ALT2);
    /* Open drain */
    PortReg_SetPcrOde(PORTB, 6, 1);

    /* i2c scl */
    PinsDrv_SetMuxModeSel(&mcu.ptb, 7, PINSDRV_MUX_ALT2);
    /* Open drain */
    PortReg_SetPcrOde(PORTB, 7, 1);
}

void I2c0_IoOption2(void)
{
    /* i2c sda */
    PinsDrv_SetMuxModeSel(&mcu.pta, 2, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(PORTA, 2, 1);
    /* i2c scl */
    PinsDrv_SetMuxModeSel(&mcu.pta, 3, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(PORTA, 3, 1);
}

void I2c0_IoOption3(void)
{
    /* i2c sda */
    PinsDrv_SetMuxModeSel(&mcu.pta, 1, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(PORTA, 1, 1);
    /* i2c scl */
    PinsDrv_SetMuxModeSel(&mcu.pta, 0, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(PORTA, 0, 1);
}

void I2cDemo_Init(void)
{
    uint8_t i = 0;

/* Select the io group to used as iic */
#if ALTFUNCIDX == 0
    I2c0_IoOption1();
#elif ALTFUNCIDX == 1
    I2c0_IoOption2();
#else
    I2c0_IoOption3();
#endif

    /* Configure i2c module */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_I2C, &g_I2cDemo_InitCfg.basicParameters.busClockFreq);

    /* Set the configuration */
    I2cDrv_SetConfig(&mcu.i2cDrv0, &g_I2cDemo_InitCfg);

    /* Enable all the i2c interrupts */
    IrqDrv_EnableIrq(I2C_IRQn);

    memset(&i2cDemo_TxRxInfo, 0, sizeof(i2cDemo_TxRxInfo));

    for(i = 0; i < I2C_DEMO_DATA_BUFFER_SIZE; i++)
    {
        i2cDemo_TxRxInfo.writeData[i] = (i + 1);
    }

    i2cDemo_TxRxInfo.writeRequest = true;
    i2cDemo_TxRxInfo.readRequest  = true;
}

int main(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the Pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* PLL_DIV2 For I2c module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_I2C, &clockConfig);

    I2cDemo_Init();

    /* forever loop */
    for(;;)
    {
        /* Trigger tx or rx data by interrupt mode */
        I2cDemo_SlaveResponseIsrRequest();
        I2cDemo_SlaveRxIsrRequest();
    }
}
