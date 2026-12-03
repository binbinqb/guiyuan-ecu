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

/*! \brief a demo shows that how to use i2c to read and write data between eeprom(AT24C128) and mcu by interrupt mode
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include "mcu.h"
#include "config.h"
#include "systick.h"
#include "at24cxx.h"

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef struct
{
    bool     stopDet;
    bool     readOver;
    bool     writeOver;
    uint8_t *readBuffer;
    uint16_t readNums;
    uint16_t readReq;
    uint16_t writeNums;
    uint16_t writeReq;
} I2c_TxRxInfoType;

typedef struct
{
    uint8_t  rxBuf[I2C_RX_BUF_SIZE];
    uint16_t writePtr;
    uint16_t readCnt;
} I2c_RxBufType;

typedef struct
{
    uint8_t  txBuf[I2C_TX_BUF_SIZE];
    uint16_t writeCnt;
} I2c_TxBufType;

typedef enum
{
    I2C_TRANSFER_IDLE = 0U,
    I2C_TRANSFER_WRITE_BUSY,
    I2C_TRANSFER_READ_BUSY,
    I2C_TRANSFER_PARAM_ERROR,
} I2c_TransferState;

/*******************************************************************************
 * the globals
 ******************************************************************************/

I2cDrv_InitCfgType i2c_InitCfg = {
    .basicParameters = {
                        .busClockFreq  = 48000000ul,
                        .sclFreq       = I2C_SPEED,
                        .addressMode   = I2CDRV_ADDR_MODE_7BIT,
                        .nodeMode      = I2CDRV_NODE_MODE_AS_MASTER,
                        .ownAddress    = 0x75,
                        .targetAddress = EEPROM_ADDRESS,
                        .restartBitEn  = true,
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
McuType          mcu;
I2c_TxRxInfoType i2c_TxRxInfo;
I2c_RxBufType    i2c_RxBuf;
I2c_TxBufType    i2c_TxBuf;

At24cxx_Type at24cxx;

I2c_TransferState I2c_WriteBytes(uint8_t *pBuffer, uint16_t numToWrite)
{
    if(0 == numToWrite || numToWrite > I2C_TX_BUF_SIZE)
    {
        return I2C_TRANSFER_PARAM_ERROR;
    }
    if(!i2c_TxRxInfo.writeNums)
    {
        i2c_TxRxInfo.writeNums = numToWrite;
        i2c_TxRxInfo.writeReq  = numToWrite;
        i2c_TxRxInfo.stopDet   = 0;
        i2c_TxBuf.writeCnt     = 0;

        if(pBuffer != NULL)
        {
            /* user has already writen data to i2c_TxBuf.txBuf */
            memcpy(i2c_TxBuf.txBuf, pBuffer, numToWrite);
        }
        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_STOP_DET, true);
        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, true);
        return I2C_TRANSFER_IDLE;
    }
    else
    {
        return I2C_TRANSFER_WRITE_BUSY;
    }
}

I2c_TransferState I2c_ReadBytes(uint8_t *pBuffer, uint16_t numToRead)
{
    if(0 == numToRead || numToRead > I2C_RX_BUF_SIZE)
    {
        return I2C_TRANSFER_PARAM_ERROR;
    }
    if(!i2c_TxRxInfo.readNums)
    {
        i2c_TxRxInfo.readNums   = numToRead;
        i2c_TxRxInfo.readReq    = numToRead;
        i2c_TxRxInfo.readBuffer = pBuffer;
        i2c_TxRxInfo.stopDet    = 0;
        i2c_TxRxInfo.readOver   = 0;
        i2c_RxBuf.writePtr      = 0;
        i2c_RxBuf.readCnt       = 0;

        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, false);
        I2cDrv_SetTxFifoThreshold(&mcu.i2cDrv0, 0);
        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_STOP_DET, true);
        if(i2c_TxRxInfo.readNums <= I2CDRV_RX_FIFO_DEPTH)
        {
            I2cDrv_SetRxFifoThreshold(&mcu.i2cDrv0, i2c_TxRxInfo.readNums - 1);
        }
        else
        {
            I2cDrv_SetRxFifoThreshold(&mcu.i2cDrv0, I2CDRV_RX_FIFO_DEPTH - 1);
        }

        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL, true);
        I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, true);
        return I2C_TRANSFER_IDLE;
    }
    else
    {
        return I2C_TRANSFER_READ_BUSY;
    }
}

static uint8_t i2c_ReadReqNum;

void I2c_ReadIsrRoutine(void)
{
    if(I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_RX_FULL) == true)
    {
        uint8_t tRxFifoCnt = I2cDrv_GetRxFifoLevel(&mcu.i2cDrv0);
        for(uint8_t i = 0; i < tRxFifoCnt; i++)
        {
            i2c_RxBuf.rxBuf[i2c_RxBuf.writePtr] = I2cReg_GetData(mcu.i2cDrv0.reg);
            i2c_RxBuf.writePtr++;
            i2c_RxBuf.writePtr &= (I2C_RX_BUF_SIZE - 1);
        }
        i2c_RxBuf.readCnt += tRxFifoCnt;

        /* if i2c_ReadReqNum < I2CDRV_RX_FIFO_DEPTH ,it means that next data package is the last package and its length is less than I2CDRV_RX_FIFO_DEPTH,should change  RxFifo threshold*/
        if(i2c_ReadReqNum < I2CDRV_RX_FIFO_DEPTH && i2c_ReadReqNum > 0)
        {
            I2cDrv_SetRxFifoThreshold(&mcu.i2cDrv0, i2c_ReadReqNum - 1);
        }
        /*  last time read data  */
        if(i2c_RxBuf.readCnt >= i2c_TxRxInfo.readNums)
        {
            memcpy(i2c_TxRxInfo.readBuffer, i2c_RxBuf.rxBuf, i2c_TxRxInfo.readNums);
            i2c_TxRxInfo.readNums = 0;
            i2c_TxRxInfo.readOver = 1;
        }
    }
}

void I2c_WriteIsrRoutine(void)
{
    if(I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY) == true)
    {
        if(i2c_TxRxInfo.writeReq)
        {
            uint8_t tWriteReqNum = i2c_TxRxInfo.writeReq <= I2CDRV_TX_FIFO_DEPTH ? i2c_TxRxInfo.writeReq : I2CDRV_TX_FIFO_DEPTH;
            bool    tRtn         = I2cDrv_RequestWriteData(&mcu.i2cDrv0, i2c_TxBuf.txBuf + i2c_TxBuf.writeCnt, tWriteReqNum);
            if(tRtn == true)
            {
                i2c_TxBuf.writeCnt += tWriteReqNum;
                i2c_TxRxInfo.writeReq -= tWriteReqNum;
            }
        }
        else if(i2c_TxRxInfo.readReq)
        {
            uint8_t tReadReqNum = i2c_TxRxInfo.readReq <= I2CDRV_RX_FIFO_DEPTH ? i2c_TxRxInfo.readReq : I2CDRV_RX_FIFO_DEPTH;
            bool    tRtn        = I2cDrv_RequestReadData(&mcu.i2cDrv0, tReadReqNum);
            if(tRtn == true)
            {
                i2c_ReadReqNum = tReadReqNum;
                i2c_TxRxInfo.readReq -= tReadReqNum;
            }
        }
        else
        {
            /* Disable TX Empty interrupt */
            I2cDrv_SetInterruptReq(&mcu.i2cDrv0, I2CDRV_ISR_SRC_TX_EMPTY, false);
            if(i2c_TxRxInfo.writeNums)
            {
                i2c_TxRxInfo.writeNums = 0;
                i2c_TxRxInfo.writeOver = 1;
            }
        }
    }
}

void I2C0_Handler(void)
{
    if(I2cDrv_GetInterruptStatus(&mcu.i2cDrv0, I2CDRV_ISR_SRC_STOP_DET) == true)
    {
        I2cDrv_ClrInterruptFlag(&mcu.i2cDrv0, I2CDRV_ISR_SRC_STOP_DET);
        i2c_TxRxInfo.stopDet = 1;
    }
    I2c_ReadIsrRoutine();
    I2c_WriteIsrRoutine();
}

void I2c_IoInit(void)
{
    /* i2c sda */
    PinsDrv_SetMuxModeSel(&mcu.pta, 2, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(mcu.pta.port, 2, 1);
    /* i2c scl */
    PinsDrv_SetMuxModeSel(&mcu.pta, 3, PINSDRV_MUX_ALT3);
    /* Open drain */
    PortReg_SetPcrOde(mcu.pta.port, 3, 1);
}

void I2c_Init(void)
{
    I2c_IoInit();
    /* Configure i2c module */
    while(!ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_I2C, &i2c_InitCfg.basicParameters.busClockFreq))
    {
    }
    /* Set the configuration */
    I2cDrv_SetConfig(&mcu.i2cDrv0, &i2c_InitCfg);
    /* Enable all the i2c interrupts */
    IrqDrv_EnableIrq(I2C0_IRQn);
    memset(&i2c_TxRxInfo, 0, sizeof(i2c_TxRxInfo));
}

uint8_t at24cReadBuf[64];
uint8_t at24cWriteBuf[64];
int main(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);

    /* Setup the Pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* PLL_DIV2 For I2c module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV2;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_I2C, &clockConfig);
    SysTick_Start();
    I2c_Init();
    At24cxx_Init(&at24cxx, (uint8_t (*)(uint8_t *, uint16_t))I2c_ReadBytes, (uint8_t (*)(uint8_t *, uint16_t))I2c_WriteBytes);

    uint32_t cnt        = 0;
    uint8_t  at24cWrite = 0;
    uint8_t  at24cRead  = 0;

    uint16_t at24cReadIdx  = 0;
    uint16_t at24cWriteIdx = 0;
    uint32_t at24cWriteOverTick, at24cReadOverTick;

    for(uint8_t i = 0; i < sizeof(at24cWriteBuf); i++)
    {
        at24cWriteBuf[i] = i + at24cWriteIdx * sizeof(at24cWriteBuf);
    }
    At24cxx_WriteBytes(&at24cxx, at24cWriteBuf, 0, sizeof(at24cWriteBuf));
    at24cWriteIdx++;
    while(1)
    {
        /* cnt is always counting*/
        cnt++;

        if(at24cWrite == 1 && SysTick_ClockExceed(at24cWriteOverTick, 20 * 1000))
        {
            if(At24cxx_ReadBytes(&at24cxx, at24cReadBuf, at24cReadIdx * sizeof(at24cReadBuf), sizeof(at24cReadBuf)) == At24cxx_TransferSuccess)
            {
                at24cReadIdx++;
                at24cWrite = 0;
            }
        }

        if(at24cRead == 1 && SysTick_ClockExceed(at24cReadOverTick, 20 * 1000))
        {
            for(uint8_t i = 0; i < sizeof(at24cWriteBuf); i++)
            {
                at24cWriteBuf[i] = i + at24cWriteIdx * sizeof(at24cWriteBuf);
            }
            if(At24cxx_WriteBytes(&at24cxx, at24cWriteBuf, at24cWriteIdx * sizeof(at24cWriteBuf), sizeof(at24cWriteBuf)) == At24cxx_TransferSuccess)
            {
                at24cWriteIdx++;
                at24cRead = 0;
            }
        }

        if(i2c_TxRxInfo.readOver)
        {
            i2c_TxRxInfo.readOver = 0;
            /**
               write user code here
             */
            at24cReadOverTick = SysTick_Clock();
            at24cRead         = 1;
        }

        if(i2c_TxRxInfo.writeOver)
        {
            i2c_TxRxInfo.writeOver = 0;
            /**
               write user code here
             */

            /* At24cxx_ReadBytes will write i2c one time,so the second time runs here means that At24cxx_WriteBytes has been finished*/
            static uint8_t tFlag = 0;
            tFlag++;
            if(tFlag % 2)
            {
                at24cWriteOverTick = SysTick_Clock();
                at24cWrite         = 1;
            }
        }
        if(i2c_TxRxInfo.stopDet)
        {
            i2c_TxRxInfo.stopDet = 0;
            if(I2cReg_GetTxAbortInfo(mcu.i2cDrv0.reg, I2C_TX_ABRT_SOURCE_ABRT_7B_ADDR_NOACK_MASK))
            {
                /* slave address noack */
            }
            if(I2cReg_GetTxAbortInfo(mcu.i2cDrv0.reg, I2C_TX_ABRT_SOURCE_ABRT_TXDATA_NOACK_MASK))
            {
                /* slave data noack */
            }
        }
    }
}
