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

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include "private_driver/mcu.h"
#include "private_driver/uds/stack/uds.h"
#include "bootloader.h"
#include "fls.h"
#include "private_driver/uds/user/uds_user.h"
#include "lin.h"
#include "private_driver/isotp_lin/isotp.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define UDS_RECV_BUF (2056)
#define UDS_SEND_BUF (512)

#define LIN_TX_BUFFER_FIFO_SIZE (32u)
int64_t Get_Cur_Time_Stamp(void);
static int8_t Uds_TxMessage(const uint32_t arbitrationId, const uint8_t *pData, const uint8_t size);
/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;
Lin_FrameTransInfoType lin_TransferInfo;
Uds_LinFrameBufferInfoType uds_LinDataInfo;
volatile uint32_t gSystick1msEvent = 0, gSystick1msCnt = 0, gTestIoEn = 0;
uint32_t gCpuClockFrequency = 0;
int64_t timer_1ms = 0;
uint8_t udsSendBuf[UDS_SEND_BUF] = {0};
uint8_t udsRecvBuf[UDS_RECV_BUF] = {0};
UdsType udsObj;

Uds_ParamsType udsParam = {
    .isotpParams.framePadding = true,
    .isotpParams.blockSize    = 0,
    .isotpParams.sendBuf      = udsSendBuf,
    .isotpParams.sendBufSize  = UDS_SEND_BUF,
    .isotpParams.recvBuf      = udsRecvBuf,
    .isotpParams.recvBufSize  = UDS_RECV_BUF,
    .isotpParams.debug        = NULL,
    .isotpParams.sendLINMsg   = Uds_TxMessage,
    .isotpParams.getTimeMs    = Get_Cur_Time_Stamp,
    .p2Server_ms              = 50,
    .p2xServer_10ms           = 500,
    .s3Server_ms              = 5000,
};

Lin_StateType linState = LIN_STATE_IDLE;

UartDrv_InitCfgType g_Lin_InitCfg = {
    .basicParameters = {
        .baudRate = 19200,
        .dataBitsNum = UARTDRV_DATA_BITS_NUM_8,
        .stopBitsNum = UARTDRV_STOP_BITS_NUM_1,
        .dataShiftDirection = UARTDRV_DATA_SHIFT_DIRECTION_LSB,
        .paritySelection = UARTDRV_PARITY_SELECT_UNUSED,
        .oneSampleBitMethod = UARTDRV_ONE_SAMPLE_BIT_METHOD_IN_1BITS,
        .overSamplingMode = UARTDRV_OVERSAMPLING_MODE_BY_16,
        .dataTransferDirect = UARTDRV_DATA_TRANSFER_TX_RX_EN},

    .extendParameters = {
        .addrDetectMode = UARTDRV_ADDR_DETECTION_MODE_ALL_BITS, 
        .addrMarkDetectValue = 0x55, .idleCharNums = UARTDRV_IDLE_CHAR_NUM_4, 
        .wakeSrc = UARTDRV_WAKE_SOURCE_IDLE_LINE,
        .breakFieldSyncBreakTxBitsNum = UARTDRV_BREAK_FIELD_SYNC_BREAK_TX_BITS_NUM_13, 
        .breakFieldDelimiterTxBitsNum = UARTDRV_BREAK_FIELD_DELIMITER_TX_BITS_NUM_1, 
        .syncBreakRxBitsNum = UARTDRV_LIN_SYNC_BREAK_RX_BITS_NUM_11, 
        .autoBaudRateMode = UARTDRV_AUTO_BAUDRATE_MODE_0, 
        .dmaSelection = UARTDRV_DMA_SELECTION_TX_RX_DIS, 
        .driverEnAssertionTime = 4, 
        .driverEnDeassertionTime = 2, 
        .driverEnablePolarityActiveInLow = true},

    .extendFeatures = {
        .wakeUpEn = false, .dmaEn = false, .autoBaudRateDetectionEn = false, 
        .rxInvertEn = false, .txInvertEn = false, .loopEn = false, 
        .cosplayer = UARTDRV_COSPLAY_LIN},
    };

/*******************************************************************************
 * the functions
 ******************************************************************************/

int64_t Get_Cur_Time_Stamp(void)
{
    return timer_1ms;
}

void SysTick_Handler(void)
{
    gSystick1msEvent++;
    timer_1ms++;
    Uds_Tick(&udsObj);
}

bool Uds_ReadOutMsg(LinFrame_MsgObjType *pRxMsg)
{
    bool ret = false;

    if (uds_LinDataInfo.wrIdx != uds_LinDataInfo.rdIdx)
    {
        memcpy(pRxMsg, &uds_LinDataInfo.UdsRxMsg[uds_LinDataInfo.rdIdx], sizeof(LinFrame_MsgObjType));
        uds_LinDataInfo.rdIdx++;
        if (uds_LinDataInfo.rdIdx >= FRAME_BUFFER_FIFO_SIZE)
        {
            uds_LinDataInfo.rdIdx = 0;
        }

        ret = true;
    }

    return ret;
}

int8_t Uds_TxMessage(const uint32_t arbitrationId, const uint8_t *pData, const uint8_t size)
{

    {
        uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].msgId = arbitrationId;
        uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].dlc = size;
        memcpy(uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].data, pData, size);
        uds_LinDataInfo.TxWrIdx++;
        if (uds_LinDataInfo.TxWrIdx >= FRAME_BUFFER_FIFO_SIZE)
        {
            uds_LinDataInfo.TxWrIdx = 0;
        }
    }
    uds_LinDataInfo.UdsTxWrDone = true;
    return ISOTP_RET_OK;
}

/*! \brief The uart0 lin slave init function.
 * \param[in] none
 * \return none
 */
static void Uart0_LinSlave_Init(void)
{
    uint8_t i = 0;
    UartDrv_InitCfgType uartInitCfg;

    /* PORT and pins as ALT4 (UART tx rx) */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_ALT4);     /* Uart rx */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_ALT4);     /* Uart tx */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 13, PINSDRV_MUX_AS_GPIO); /* LIN module control */
    PinsDrv_SetPinDirection(&mcu.ptc, 13, 1);                 /* set to output */
    PinsDrv_WritePin(&mcu.ptc, 13, 1);                        /* set to high to active lin transceiver */

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = 19200;
    uartInitCfg.extendFeatures.cosplayer = UARTDRV_COSPLAY_LIN;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART0, &uartInitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv0, &uartInitCfg);

    UartDrv_SetRxWater(&mcu.uartDrv0, 0);
    UartDrv_SetRxWater(&mcu.uartDrv0, 0);

    UartDrv_SetInterruptReq(&mcu.uartDrv0, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
    UartDrv_SetInterruptReq(&mcu.uartDrv0, UARTDRV_ISR_SRC_RX_FULL, true);

    /* Enable all the uart0 interrupts in the NVIC interrupt controller */
    IrqDrv_EnableIrq(UART0_RxTx_IRQn);

    for (int i = 0; i < LIN_DATA_BUFFER_SIZE; i++)
    {
        lin_TransferInfo.rxData.frame.data[i] = 0x00;
    }

    for (int i = 0; i < LIN_DATA_BUFFER_SIZE; i++)
    {
        lin_TransferInfo.txData.frame.data[i] = i + 0x80;
    }
    lin_TransferInfo.txData.frame.checkSum = Lin_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &lin_TransferInfo.txData, (uint8_t)LIN_DATA_BUFFER_SIZE);

    linState = LIN_STATE_IDLE;
}

/*! \brief The uart0 for lin receive interrupt handling function.
 * \param[in] none
 * \return none
 */
void LinSlaveRxIsrRoutine(void)
{
    uint8_t i = 0;
    uint8_t tRxCnt = 0;
    uint8_t tTxFreeCnt = 0;
    uint8_t tCheckSum = 0;
    
    if (UartDrv_GetStatus(&mcu.uartDrv0, UARTDRV_STATUS_LBDT_DONE))
    {
        UartDrv_ClearStatus(&mcu.uartDrv0, UARTDRV_STATUS_LBDT_DONE);

        lin_TransferInfo.rxCnt = 0;
        lin_TransferInfo.txCnt = 0;
        linState = LIN_STATE_SYNC_HEDADER;
        lin_TransferInfo.rxData.frame.syncHeader = 0;
        lin_TransferInfo.rxData.frame.pid = 0;
    }

    if (UartDrv_GetStatus(&mcu.uartDrv0, UARTDRV_STATUS_RDRF))
    {
        if (UartDrv_IsInterruptEnabled(&mcu.uartDrv0, UARTDRV_ISR_SRC_RX_FULL) == true)
        {
            switch (linState)
            {
            case LIN_STATE_SYNC_HEDADER:
                lin_TransferInfo.rxData.frame.syncHeader = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);
                if (lin_TransferInfo.rxData.frame.syncHeader == LIN_SYNC_HEADER)
                {
                    linState = LIN_STATE_PID;
                }
                else
                {
                    linState = LIN_STATE_IDLE;
                }
                break;
            case LIN_STATE_PID:
                lin_TransferInfo.rxCnt = 0;
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv0);
                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        if (i == 0)
                        {
                            lin_TransferInfo.rxData.frame.pid = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);
                        }
                        else
                        {
                            lin_TransferInfo.rxData.frame.data[lin_TransferInfo.rxCnt] = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);
                            lin_TransferInfo.rxCnt++;
                        }
                    }

                    /* Check the received data is the transmitted pid */
                    if (lin_TransferInfo.rxData.frame.pid == LIN_3D_PID)
                    {
                        unsigned RxMsgIdx = (uds_LinDataInfo.wrIdx == 0) ? (FRAME_BUFFER_FIFO_SIZE) : (uds_LinDataInfo.wrIdx - 1);
                        if (uds_LinDataInfo.UdsRxMsg[RxMsgIdx].data[0] != 0x0) /* if start after flashing the data[0] would be 0x0 ,this case should be considerated  */
                        {
                            if (uds_LinDataInfo.UdsRxMsg[RxMsgIdx].data[0] != ISOTP_NODE_LOCAL_NAD) /* Check the received nad is same with local */
                            {
                                return;
                            }
                        }

                        if (uds_LinDataInfo.UdsTxWrDone == false) /* Check if the uds process is over after tp layer dealing */
                        {
                            return;
                        }

                        Lin_MovUdsDataToSend(&uds_LinDataInfo, &lin_TransferInfo);
                        lin_TransferInfo.txData.frame.checkSum = Lin_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &lin_TransferInfo.txData, (uint8_t)LIN_DATA_BUFFER_SIZE);
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv0);
                        lin_TransferInfo.txCnt = 0;

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv0, lin_TransferInfo.txData.frame.data[lin_TransferInfo.txCnt]);
                            lin_TransferInfo.txCnt++;
                            if (lin_TransferInfo.txCnt >= LIN_DATA_BUFFER_SIZE)
                            {
                                break;
                            }
                        }

                        linState = LIN_STATE_DATA;
                    }
                    else if (lin_TransferInfo.rxData.frame.pid == LIN_3C_PID)
                    {
                        linState = LIN_STATE_DATA;
                        lin_TransferInfo.txCnt = 0;
                    }
                    else
                    {
                        linState = LIN_STATE_IDLE;
                        lin_TransferInfo.txCnt = 0;
                        lin_TransferInfo.rxCnt = 0;
                    }
                }
                break;
            case LIN_STATE_DATA:
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv0);

                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        if (lin_TransferInfo.rxCnt < LIN_DATA_BUFFER_SIZE)
                        {
                            lin_TransferInfo.rxData.frame.data[lin_TransferInfo.rxCnt] = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);
                            lin_TransferInfo.rxCnt++;
                        }
                        else
                        {

                            if (lin_TransferInfo.rxData.frame.pid == LIN_3D_PID)
                            {
                                UartDrv_RxData(&mcu.uartDrv0);
                            }
                            else
                            {
                                linState = LIN_STATE_CHECKSUM;
                                break;
                            }
                        }
                    }
                }

                if (lin_TransferInfo.rxData.frame.pid == LIN_3D_PID)
                {
                    if (uds_LinDataInfo.UdsTxWrDone == false)
                    {
                        return;
                    }
                    if (lin_TransferInfo.txCnt < LIN_DATA_BUFFER_SIZE)
                    {
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv0);

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv0, lin_TransferInfo.txData.frame.data[lin_TransferInfo.txCnt]);
                            lin_TransferInfo.txCnt++;
                            if (lin_TransferInfo.txCnt >= LIN_DATA_BUFFER_SIZE)
                            {
                                break;
                            }
                        }
                    }
                    else
                    {
                        if (lin_TransferInfo.rxCnt == lin_TransferInfo.txCnt)
                        {
                            /* tx data finished */
                            UartDrv_TxData(&mcu.uartDrv0, lin_TransferInfo.txData.frame.checkSum);
                            linState = LIN_STATE_CHECKSUM;
                        }
                    }
                }
                break;
            case LIN_STATE_CHECKSUM:
                tCheckSum = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);

                lin_TransferInfo.rxData.frame.checkSum = Lin_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &lin_TransferInfo.rxData, lin_TransferInfo.rxCnt);
                if (lin_TransferInfo.rxData.frame.checkSum == tCheckSum)
                {
                    /* One frame lin message has been transmitted(send or receive) successfully */
                    if (lin_TransferInfo.rxData.frame.pid == LIN_3C_PID)
                    {
                        Lin_SFrameInsertToBuf(&uds_LinDataInfo, &lin_TransferInfo);
                    }
                    linState = LIN_STATE_IDLE;
                    lin_TransferInfo.txCnt = 0;
                }
                else
                {
                    linState = LIN_STATE_IDLE;
                    lin_TransferInfo.txCnt = 0;
                    lin_TransferInfo.rxCnt = 0;
                }
                break;
            default:
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv0);
                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        UartDrv_RxData(&mcu.uartDrv0);
                    }
                }
                break;
            }
        }
    }

    if (linState == LIN_STATE_IDLE)
    {
        UartReg_EnableLineBreakDetectFeature(mcu.uartDrv0.reg, true);
    }
}

void UART0_RxTx_Handler(void)
{
    LinSlaveRxIsrRoutine();
}

int main(void)
{
    LinFrame_MsgObjType udsDataFrame;

    /* Setup the clock */
    ClockDrv_ModuleClkConfigType clockConfig;

    IrqDrv_DisableGlobalInterrupt();
    {
        /* Initialize all MCU drivers: flash drv included */
        Mcu_Init(&mcu);

        /* Setup the Pll div2 clock */
        clockConfig.gating = true;
        clockConfig.source = CLOCKDRV_PLL;
        clockConfig.div = 1;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

        /* Enable the clock for all port peripheral */
        clockConfig.gating = true;
        clockConfig.div = 1;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
        clockConfig.gating = true;
        clockConfig.div = 1;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &clockConfig);

        /* CLOCKDRV_PLL_DIV2 For Uart0 module clock source */
        clockConfig.gating = true;
        clockConfig.source = CLOCKDRV_PLL_DIV2;
        ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART0, &clockConfig);

        PinsDrv_SetMuxModeSel(&mcu.ptd, 1, PINSDRV_MUX_AS_GPIO);
        PinsDrv_SetPinDirection(&mcu.ptd, 1, 1);
        PinsDrv_SetPullSel(&mcu.ptd, 1, PINSDRV_INTERNAL_PULL_UP);
        PinsDrv_WritePin(&mcu.ptd, 1, 0);

        Uart0_LinSlave_Init();

        memset(&uds_LinDataInfo, 0, sizeof(uds_LinDataInfo));
        uds_LinDataInfo.UdsTxWrDone = true;
    }

    /* UDS init */
    Uds_UserInit(&udsObj, &udsParam);

    Bootloader_Init(&mcu.flashDrv, &udsObj, &Uds_PositiveResponse, &Uds_NegativeResponse);

    /* Set system tick clock, 1ms event */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &gCpuClockFrequency);
    SysTick_Config(gCpuClockFrequency / 1000u);

    IrqDrv_EnableIrq(SysTick_IRQn);

    IrqDrv_EnableGlobalInterrupt();

    while (1)
    {
       if (gSystick1msEvent > 0u)
        {
            gSystick1msEvent = 0;
            gSystick1msCnt++;

            if (gSystick1msCnt >= 2)
            {
                gSystick1msCnt = 0;
                /* Test Io */
                if (gTestIoEn == 0)
                {
                    gTestIoEn = 1;
                    PinsDrv_WritePin(&mcu.ptd, 1, 1);
                }
                else
                {
                    gTestIoEn = 0;
                    PinsDrv_WritePin(&mcu.ptd, 1, 0);
                }
            }

            /* Handler user routine */
            if (Uds_ReadOutMsg(&udsDataFrame) == true)
            {
                IsoTp_HandleIncomingLINMsg(&udsObj.isotp, udsDataFrame.msgId, udsDataFrame.data, udsDataFrame.dlc);
            }

            Bootloader_TimingProcess(1);
            Uds_Run(&udsObj);
            Bootloader_StateProc();
        }
    }
}
