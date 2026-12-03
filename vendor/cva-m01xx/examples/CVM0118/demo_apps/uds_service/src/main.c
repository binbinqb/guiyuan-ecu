/*
 * Copyright (c) 2023, Shenzhen CVA Innovation CO.,LTD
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

/*! \brief This example is a simple example of uds service application
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include <stdbool.h>
#include "mcu.h"
#include "uds_user.h"


/*******************************************************************************
 * the defines
 ******************************************************************************/

/* server listens for physical (1:1) messages on this CAN ID */
#define SRV_PHYS_RECV_ID (0x701)

/* server listens for functional (1:n) messages on this CAN ID */
#define SRV_FUNC_RECV_ID (0x7DF)

/* server responds on this CAN ID */
#define SRV_SEND_ID (0x700)

#define UDS_RECV_BUF    (512)
#define UDS_SEND_BUF    (512)

#define CAN_BUFF_MAX_NUM    (32)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum
{
    CAN_MSGOBJ_STD_RX_PHYS,
    CAN_MSGOBJ_STD_RX_FUNC,
    CAN_MSGOBJ_STD_TX,
    CAN_MSGOBJ_NUM,
} Uds_CanMsgType;

typedef struct _UdsCanData_t
{
    uint32_t    id;
    uint8_t     data[8];
    uint8_t     len;
}Uds_CanDataType;

typedef struct _UdsCanRcvBuf_t
{
    Uds_CanDataType    dataBuf[CAN_BUFF_MAX_NUM];
    uint32_t        wIdx;
    uint32_t        rIdx;
}Uds_CanRcvBufType;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/
int64_t GetCurTimeStamp(void);
int8_t SendCanMessage(const uint32_t arbitrationId, const uint8_t* pData, const uint8_t size);

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;

static int64_t timer1ms = 0;

const FlexCanDrv_MsgCfgType msgCfgObj[CAN_MSGOBJ_NUM] = {
    {CAN_MSGOBJ_STD_RX_PHYS, 1, SRV_PHYS_RECV_ID, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8,  false, true, 0}, /* CAN_MSGOBJ_STD_RX_PHYS */
    {CAN_MSGOBJ_STD_RX_FUNC, 1, SRV_FUNC_RECV_ID, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8,  false, true, 0}, /* CAN_MSGOBJ_STD_RX_FUNC */
    {CAN_MSGOBJ_STD_TX, 1, SRV_SEND_ID, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, false,  false, 0}, /* CAN_MSGOBJ_STD_TX */
};

UdsType udsObj;

uint8_t udsSendBuf[UDS_SEND_BUF] = {0};
uint8_t udsRecvBuf[UDS_RECV_BUF] = {0};

Uds_ParamsType udsParam = {
    .isotpParams.framePadding = true,
    .isotpParams.blockSize = 2,
    .isotpParams.recvPhysId = SRV_PHYS_RECV_ID,
    .isotpParams.recvFuncId = SRV_FUNC_RECV_ID,
    .isotpParams.sendid = SRV_SEND_ID,
    .isotpParams.sendBuf = udsSendBuf,
    .isotpParams.sendBufSize = UDS_SEND_BUF,
    .isotpParams.recvBuf = udsRecvBuf,
    .isotpParams.recvBufSize = UDS_RECV_BUF,
    .isotpParams.debug = NULL,
    .isotpParams.sendCanMsg = SendCanMessage,
    .isotpParams.getTimeMs = GetCurTimeStamp,
    .p2Server_ms = 50,
    .p2xServer_10ms = 500,
    .s3Server_ms = 5000,
};

Uds_CanRcvBufType stUdsRcvBuf = {0};

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/
/*! \brief systick interrupt handler
 * \param[in] none
 * return none
 */
void SysTick_Handler(void)
{
    timer1ms ++;

    Uds_Tick(&udsObj);
}

/*! \brief get current time stamp
 * \param[in] none
 * return none
 */
int64_t GetCurTimeStamp(void)
{
    return timer1ms;
}

/*! \brief save current received can message
 * \param[in] id:can message id
 *            pData:point to the can message data
 *            len:can message data length
 * return none
 */
static void SaveCurCanMsg(uint32_t id, uint8_t *pData, uint8_t len)
{
    Uds_CanRcvBufType    *pDataBuf = &stUdsRcvBuf;
    uint32_t        saveIdx = 0;

    if(len == 0 || len > 8)    return;

    /* polyspace-begin DEFECT:UNREACHABLE [No action planned:Medium] "Still reserve though it's maybe unreachable" */
    saveIdx = (pDataBuf->wIdx % CAN_BUFF_MAX_NUM);

    pDataBuf->dataBuf[saveIdx].id = id;

    pDataBuf->dataBuf[saveIdx].len = len;

    memcpy(pDataBuf->dataBuf[saveIdx].data, pData, len);

    if (pDataBuf->wIdx >= (pDataBuf->rIdx + CAN_BUFF_MAX_NUM))
    {
        pDataBuf->wIdx++;
        pDataBuf->rIdx++;
    }
    else
    {
        pDataBuf->wIdx++;
    }
    /* polyspace-end DEFECT:UNREACHABLE [No action planned:Medium] "Still reserve though it's maybe unreachable" */
}

/*! \brief CAN0 message buffer 0 - 31 interrupt handler
 * \param[in] none
 * return none
 */
void CAN_ORed_0_31_MB_Handler()
{
    FlexCanDrv_MsgObjType rxMsgObj;

    for(uint8_t i = 0; i < CAN_MSGOBJ_NUM - 1; i++)
    {
        rxMsgObj.msgBufId = i;

        if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &rxMsgObj))
        {
            /* clear message buffer interrupt flag */
            FlexCanDrv_ClearMsgObjFlag(&(mcu.flexCanDrv), &rxMsgObj);

            /* get the new message data */
            FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &rxMsgObj);

            SaveCurCanMsg(rxMsgObj.msgId, rxMsgObj.data, rxMsgObj.dlc);
        }
    }
}

/*! \brief Millisecond delay
 * \param[in] ms:The number of milliseconds to delay
 * return none
 */
static void MsDelay(uint32_t ms)
{
    int64_t startTimeCnt = 0;
    int64_t currentTimeCnt = 0;
    int64_t timeCnt = 0;

    startTimeCnt = timer1ms;

    while(1)
    {
        currentTimeCnt = timer1ms;

        if(currentTimeCnt >= startTimeCnt)
        {
            timeCnt = currentTimeCnt - startTimeCnt;
        }
        else if(currentTimeCnt < startTimeCnt)
        {
            timeCnt = 0xFFFFFFFFFFFFFFFFUL - startTimeCnt + currentTimeCnt;
        }

        if(timeCnt > ms)
        {
            break;
        }
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    uint32_t sysClkFreq = 0;
    ClockDrv_ModuleClkConfigType clockConfig;

    /* set systick work at 1ms period */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &sysClkFreq);
    SysTick_Config(sysClkFreq / 1000);

    /* enable SOSC DIV clock */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV, &clockConfig);

    /* enable PORT clock */
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
}

/*! \brief Initialize CAN related pins, CAN controller and messages .
 * \param[in] none
 * \return none
 */
static void Can_Init(void)
{
    FlexCanDrv_ControllerCfgType flexCanCfg;

    /* set PTC1 MUX as GPIO */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 1, PINSDRV_MUX_AS_GPIO);
    /* set PTC1 as GPIO output */
    PinsDrv_SetPinDirection(&mcu.ptc, 1, 1);
    /* set PTC1 as high to control CAN transceiver STB */
    PinsDrv_WritePin(&mcu.ptc, 1, 0);

    /* set PTE4 as MUX 5 - CAN0.RX */
    PinsDrv_SetMuxModeSel(&mcu.pte, 4, PINSDRV_MUX_ALT5);

    /* set PTE5 as MUX 5 - CAN0.TX */
    PinsDrv_SetMuxModeSel(&mcu.pte, 5, PINSDRV_MUX_ALT5);

    /* initializes the structure variable */
    memset((void *)&flexCanCfg, 0, sizeof(FlexCanDrv_ControllerCfgType));

    /* get CAN controller default configuration */
    FlexCanDrv_GetDefaultCfg(&flexCanCfg);

    flexCanCfg.clkSrc                      = FLEXCANDRV_CLKSRC_CHICLK;
    flexCanCfg.msgNum                      = CAN_MSGOBJ_NUM;
    flexCanCfg.msgCfg                      = msgCfgObj;

    flexCanCfg.bitTiming.prescalerDiv      = 10;
    flexCanCfg.bitTiming.propSeg           = 6;
    flexCanCfg.bitTiming.phaseSeg1         = 5;
    flexCanCfg.bitTiming.phaseSeg2         = 4;
    flexCanCfg.bitTiming.resyncJumpWidth   = 2;

    /* If CANFD is not used and CAN 2.0 required,
     * the following configuration not needed.
     */
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    flexCanCfg.fdBitTiming.prescalerDiv    = 4;
    flexCanCfg.fdBitTiming.propSeg         = 4;
    flexCanCfg.fdBitTiming.phaseSeg1       = 3;
    flexCanCfg.fdBitTiming.phaseSeg2       = 2;
    flexCanCfg.fdBitTiming.resyncJumpWidth = 2;
    flexCanCfg.fdEnable                    = 1;
    flexCanCfg.msgBufDataLenSel            = FLEXCANDRV_MB_SIZE_BYTE_64;
#endif
    /* initialize CAN module */
    FlexCanDrv_Configure(&(mcu.flexCanDrv), &flexCanCfg);

    /* enable CAN0 mailbox 0 - 31 interrupt */
    NVIC_EnableIRQ(CAN_ORed_0_31_MB_IRQn);
}

/*! \brief read can message from received can message buffer
 * \param[in] pUdsReadData:point to the data read from received can message buffer
 * \return none
 */
uint8_t ReadUdsCanRcvMsg(Uds_CanDataType *pUdsReadData)
{
    Uds_CanRcvBufType    *pDataBuf = &stUdsRcvBuf;
    uint32_t           readIdx = 0;
    uint8_t            ret = 0;

    if (pUdsReadData == NULL)
    {
        return ret;
    }

    /* polyspace-begin DEFECT:UNREACHABLE [No action planned:Medium] "Still reserve though it's maybe unreachable" */
    if (pDataBuf->wIdx > pDataBuf->rIdx)
    {
        readIdx = (pDataBuf->rIdx % CAN_BUFF_MAX_NUM);

        memcpy(pUdsReadData, &pDataBuf->dataBuf[readIdx], sizeof(Uds_CanDataType));

        IrqDrv_DisableGlobalInterrupt();
        pDataBuf->rIdx++;
        IrqDrv_EnableGlobalInterrupt();

        ret = 1;
    }
    else if (pDataBuf->wIdx < pDataBuf->rIdx)
    {
        if (pDataBuf->wIdx == 0)
        {
            pDataBuf->rIdx = 0;
        }
        else
        {
            pDataBuf->rIdx = pDataBuf->wIdx - 1;
        }
    }
    else
    {
        pDataBuf->rIdx = 0;
        pDataBuf->wIdx = 0;
    }

    return ret;
    /* polyspace-end DEFECT:UNREACHABLE [No action planned:Medium] "Still reserve though it's maybe unreachable" */
}

/*! \brief send can message
 * \param[in] arbitrationId:can message id
 *            pData:point to the can message data
 *            size:can message data length
 * return none
 */
int8_t SendCanMessage(const uint32_t arbitrationId, const uint8_t* pData, const uint8_t size)
{
    FlexCanDrv_MsgObjType txMsgObj;

    txMsgObj.msgBufId = CAN_MSGOBJ_STD_TX;
    txMsgObj.dlc = size;
    memcpy(&txMsgObj.data[0], pData, size);

    FlexCanDrv_SetTxMsg(&(mcu.flexCanDrv), &txMsgObj);
    /* transmit standard CAN Tx message */
    FlexCanDrv_TransmitMsg(&(mcu.flexCanDrv), &txMsgObj);

    return ISOTP_RET_OK;
}

int main(void)
{
    Uds_CanDataType    udsDataFrame;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* CAN init */
    Can_Init();

    /* UDS init */
    Uds_UserInit(&udsObj, &udsParam);

    MsDelay(2000);

    while(1)
    {
        if(ReadUdsCanRcvMsg(&udsDataFrame))
        {
            IsoTp_HandleIncomingCanMsg(&udsObj.isotp, udsDataFrame.id, udsDataFrame.data, udsDataFrame.len);
        }

        Uds_Run(&udsObj);

        MsDelay(5);
    }
}

