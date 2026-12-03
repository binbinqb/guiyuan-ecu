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

/*! \brief a bootloader asw project
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include "mcu.h"
#include "private_driver/uds/stack/uds.h"
#include "private_driver/uds/user/uds_user.h"
#include "lin.h"
/*******************************************************************************
 * the defines
 ******************************************************************************/
#define UDS_RECV_BUF         (512)
#define UDS_SEND_BUF         (512)

#define LIN_TX_BUFFER_FIFO_SIZE        (32u)

int64_t Get_Cur_Time_Stamp(void);
int8_t Uds_TxMessage(uint32_t msgId, const uint8_t* pData, const uint8_t size);

/* Indication value with boot loader request from asw */
#define ASW_BOOT_REQ_ACTIVE   (0x55AAAA55ul)
/* Asw code head id to show asw is not empty */
#define ASW_HEAD_MASK         (0xAABBCCDDul)

#define ASW_VECTOR_START_ADDR 0xc000ul
static void Lin_Init(void);
/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum
{
    UDS_MSG_IDX_STD_RX_PHYS,
    UDS_MSG_IDX_STD_RX_FUNC,
    UDS_MSG_IDX_STD_RX_TEST1,
    UDS_MSG_IDX_STD_RX_TEST2,
    UDS_MSG_IDX_STD_TX_TEST1,
    UDS_MSG_IDX_STD_TX,
    UDS_MSG_IDX_STD_TEST1,
    UDS_MSG_IDX_STD_TEST2,

    UDS_MSG_IDX_NUM
} Uds_MsgIdIdxType;


/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType                      mcu;
Lin_FrameTransInfoType       lin_TransferInfo;
Uds_LinFrameBufferInfoType   uds_LinDataInfo;
volatile uint32_t            gSystick1msEvent = 0, gSystick1msCnt = 0, gTestRunCnt = 0, gTestIoEn = 0, gSysTick1sCnt = 0;
uint32_t                     gCpuClockFrequency       = 0;
int64_t                      timer_1ms                = 0;
uint8_t                      udsSendBuf[UDS_SEND_BUF] = {0};
uint8_t                      udsRecvBuf[UDS_RECV_BUF] = {0};

UdsType                      udsObj;
uint8_t                      txMsgBuf[8]                = {0};
uint8_t                      aswVersion                 = 1;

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
UartDrv_InitCfgType g_LinDemo_InitCfg = {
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


static uint32_t         sAswBoot_Req __attribute__((used, section(".bss.no_init")))  = 0;
volatile const uint32_t sAswHeader __attribute__((used, section(".asw_header"))) = ASW_HEAD_MASK;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void Asw_SetBootloaderRequest(void)
{
    sAswBoot_Req = ASW_BOOT_REQ_ACTIVE;
}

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
        uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].msgId=arbitrationId;
        uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].dlc = size;
        memcpy(uds_LinDataInfo.UdsTxMsg[uds_LinDataInfo.TxWrIdx].data,pData,size);
        uds_LinDataInfo.TxWrIdx++;
        if (uds_LinDataInfo.TxWrIdx >= FRAME_BUFFER_FIFO_SIZE)
        {
            uds_LinDataInfo.TxWrIdx = 0;
        }
    }
    return ISOTP_RET_OK;
}

static void Lin_Init(void)
{
    memset(&uds_LinDataInfo, 0, sizeof(uds_LinDataInfo));
    IRQn_Type tIrqType = UART0_RxTx_IRQn;

    PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_ALT4);
    PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_ALT4);
    PinsDrv_SetMuxModeSel(&mcu.ptc, 13, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptc, 13, 1);
    PinsDrv_SetPin(&mcu.ptc, 13);

    lin_TransferInfo.uartDrv = mcu.uartDrv0;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART0,
                     &g_LinDemo_InitCfg.basicParameters.busClockFreq);

    UartDrv_InitCfgType uartInitCfg;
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

    NVIC_EnableIRQ(tIrqType);

    for(int i = 0; i < LIN_DATA_BUFFER_SIZE; i++)
    {
        lin_TransferInfo.rxData.frame.data[i] = 0x00;
    }

    for(int i = 0; i < LIN_DATA_BUFFER_SIZE; i++)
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
            switch(linState)
            {
            case LIN_STATE_SYNC_HEDADER:
                lin_TransferInfo.rxData.frame.syncHeader = (uint8_t)(UartDrv_RxData(&mcu.uartDrv0) & 0xFF);
                if(lin_TransferInfo.rxData.frame.syncHeader == LIN_SYNC_HEADER)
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
                    	Lin_MovUdsDataToSend(&uds_LinDataInfo, &lin_TransferInfo);
                        lin_TransferInfo.txData.frame.checkSum = Lin_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &lin_TransferInfo.txData, (uint8_t)LIN_DATA_BUFFER_SIZE);
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv0);
                        lin_TransferInfo.txCnt = 0;

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv0, lin_TransferInfo.txData.frame.data[lin_TransferInfo.txCnt]);
                            lin_TransferInfo.txCnt++;
                            if(lin_TransferInfo.txCnt >= LIN_DATA_BUFFER_SIZE)
                            {
                                break;
                            }
                        }

                        linState = LIN_STATE_DATA;
                    }
                    else if(lin_TransferInfo.rxData.frame.pid == LIN_3C_PID)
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
                        if(lin_TransferInfo.rxCnt < LIN_DATA_BUFFER_SIZE)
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
                    if (lin_TransferInfo.txCnt < LIN_DATA_BUFFER_SIZE)
                    {
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv0);

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv0, lin_TransferInfo.txData.frame.data[lin_TransferInfo.txCnt]);
                            lin_TransferInfo.txCnt++;
                            if(lin_TransferInfo.txCnt >= LIN_DATA_BUFFER_SIZE)
                            {
                                break;
                            }
                        }
                    }
                    else
                    {
                        if(lin_TransferInfo.rxCnt == lin_TransferInfo.txCnt)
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
                    if(lin_TransferInfo.rxData.frame.pid == LIN_3C_PID)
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

    if(linState == LIN_STATE_IDLE)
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
     LinFrame_MsgObjType   udsDataFrame;
     IrqDrv_DisableGlobalInterrupt();

     /* Setup the clock */
     ClockDrv_ModuleClkConfigType clockConfig;

     /* Initialize all MCU drivers: flash drv included */
     Mcu_Init(&mcu);

     /* Setup the Pll div2 clock */
     clockConfig.gating = true;
     clockConfig.source = CLOCKDRV_PLL;
     clockConfig.div    = 1;
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

     /* Enable the clock for all ports */
     clockConfig.gating = true;
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

       /* enable UART clock */
      /* PLL_DIV2 For Uart module clock source */
     clockConfig.gating = true;
     clockConfig.source = CLOCKDRV_PLL_DIV2;
     ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART0, &clockConfig);

     {
         PinsDrv_SetMuxModeSel(&mcu.ptd, 3, PINSDRV_MUX_AS_GPIO);
         PinsDrv_SetPinDirection(&mcu.ptd, 3, 1);
         PinsDrv_SetPullSel(&mcu.ptd, 3, PINSDRV_INTERNAL_PULL_UP);
         PinsDrv_WritePin(&mcu.ptd, 3, 1);

         PinsDrv_SetMuxModeSel(&mcu.pta, 17, PINSDRV_MUX_AS_GPIO);
         PinsDrv_SetPinDirection(&mcu.pta, 17, 1);
         PinsDrv_SetPullSel(&mcu.pta, 17, PINSDRV_INTERNAL_PULL_UP);
         PinsDrv_WritePin(&mcu.pta, 17, 1);

         PinsDrv_SetMuxModeSel(&mcu.ptd, 1, PINSDRV_MUX_AS_GPIO);
         PinsDrv_SetPinDirection(&mcu.ptd, 1, 1);
         PinsDrv_SetPullSel(&mcu.ptd, 1, PINSDRV_INTERNAL_PULL_UP);
         PinsDrv_WritePin(&mcu.ptd, 1, 0);
     }

      /* LIN init */
     Lin_Init();

     /* UDS init */
     Uds_UserInit(&udsObj, &udsParam);
     /* Set system tick clock, 1ms event */
     ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &gCpuClockFrequency);
     SysTick_Config(gCpuClockFrequency / 1000u);
     IrqDrv_EnableIrq(SysTick_IRQn);

     PinsDrv_WritePin(&mcu.ptd, 3, 0);
     PinsDrv_WritePin(&mcu.pta, 17, 0);

     IrqDrv_EnableGlobalInterrupt();

     while(1)
    {
        if(gSystick1msEvent > 0u)
        {
            if(udsObj.session == UDS_SESSION_PROGRAMMING)
            {
                Asw_SetBootloaderRequest();

                ResetDrv_SoftwareResetModule(&mcu.resetDrv, RESETDRV_SWRESET_SYS);
            }

            gSystick1msEvent--;
            gSystick1msCnt++;
            gSysTick1sCnt++;

            if(aswVersion == 0)
            {
                if(gSysTick1sCnt >= 1000)
                {
                    gSysTick1sCnt = 0;
                    if(gTestIoEn == 0)
                    {
                        gTestIoEn = 1;
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                    }
                    else
                    {
                        gTestIoEn = 0;
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 0);
                    }
                }

                if(gSystick1msCnt >= 2)
                {
                    
                }
            }
            else if(aswVersion == 1)
            {
                if(gSystick1msCnt >= 10)
                {
                    
                }

                if(gSysTick1sCnt >= 1000)
                {
                    static uint8_t blueLed = 0, redLed = 0, greenLed = 0;

                    gSysTick1sCnt = 0;
                    if(blueLed == 0 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 0;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.ptd, 1, 0);
                        PinsDrv_WritePin(&mcu.pta, 17, 0);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 1;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 1)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.ptd, 1, 1);
                        PinsDrv_WritePin(&mcu.pta, 17, 1);
                        blueLed  = 0;
                        redLed   = 0;
                        greenLed = 0;
                    }
                }
            }

            /* Handler user routine */
            if(Uds_ReadOutMsg(&udsDataFrame) == true)
            {
                udsDataFrame.dlc=8;
                IsoTp_HandleIncomingLINMsg(&udsObj.isotp, udsDataFrame.msgId, udsDataFrame.data, udsDataFrame.dlc);
            }

            Uds_Run(&udsObj);
        }
    }
}
