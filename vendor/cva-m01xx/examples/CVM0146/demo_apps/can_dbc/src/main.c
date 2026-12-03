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

/*! \brief This project is an example showing how to interacted with dbc parsing.
 *         The file generated can be used to encode outcoming CAN messages and
 *         decode received messages.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include "dbc_comm_user.h"
#include "dbc_generated.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define MESSAGE1_BUF_ID  (0)
#define MESSAGE1_BUF_LEN (4)

#define MESSAGE2_BUF_ID  (4)
#define MESSAGE2_BUF_LEN (1)

#define MESSAGE3_BUF_ID  (5)
#define MESSAGE3_BUF_LEN (1)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType     mcu;
DbcCommType dbcComm;

/*******************************************************************************
 * the functions
 ******************************************************************************/

static void DbcComm_SendCanMsgImpl(DbcComm_CanNodeType node, const DbcComm_CanMsgType *pMsg)
{
    FlexCanDrv_MsgObjType msgObj;
    /* find the corresponding buffer id */
    switch(pMsg->id)
    {
    case DBC_GENERATED_MESSAGE2_FRAME_ID:
        msgObj.msgBufId = MESSAGE2_BUF_ID;
        break;
    case DBC_GENERATED_MESSAGE3_FRAME_ID:
        msgObj.msgBufId = MESSAGE3_BUF_ID;
        break;
    default:
        return;
    }
    /* load new data in standard CAN Tx message */
    for(uint8_t i = 0; i < 8; i++)
    {
        msgObj.data[i] = pMsg->data[i];
    }
    /* set CAN Tx message */
    FlexCanDrv_SetTxMsg(&mcu.flexCanDrv0, &msgObj);
    /* transmit standard CAN Tx message */
    FlexCanDrv_TransmitMsg(&mcu.flexCanDrv0, &msgObj);
}

int main(void)
{
    /* Disable global interrupt */
    IrqDrv_DisableGlobalInterrupt();

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    ClockDrv_ModuleClkConfigType clockConfig;
    /* enable PORT clock */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);
    /* enable SOSC DIV2 clock for CAN */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &clockConfig);

    /* Pins init */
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

    /* CAN module initialize */
    const FlexCanDrv_MsgCfgType msgCfgObj[] = {
        {MESSAGE1_BUF_ID, MESSAGE1_BUF_LEN, DBC_GENERATED_MESSAGE1_FRAME_ID, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, false, false, 0xffffffff},
        {MESSAGE2_BUF_ID, MESSAGE2_BUF_LEN, DBC_GENERATED_MESSAGE2_FRAME_ID, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, false, false, 0xffffffff},
        {MESSAGE3_BUF_ID, MESSAGE3_BUF_LEN, DBC_GENERATED_MESSAGE3_FRAME_ID, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, false, false, 0xffffffff},
    };
    const FlexCanDrv_ControllerCfgType flexCanCfg = {
        /* nominal baudrate: 500k = 16M / 4 / (3 + 2 + 2 + 1)
         * sample point    : 75% */
        .bitTiming.prescalerDiv    = 4,
        .bitTiming.propSeg         = 3,
        .bitTiming.phaseSeg1       = 2,
        .bitTiming.phaseSeg2       = 2,
        .bitTiming.resyncJumpWidth = 2,
        .clkSrc                    = FLEXCANDRV_CLKSRC_OSC,
        .fifoEnable                = 0,
        .dmaEnable                 = 0,
        .rxMBGlobalMask            = 0xFFFFFFFF,
        .individualMaskEnable      = 0,
        .loopbackEnable            = 0,
        .tdcEnable                 = 0,
        .tdcOffset                 = 0,
        .msgNum                    = sizeof(msgCfgObj) / sizeof(FlexCanDrv_MsgCfgType),
        .msgCfg                    = msgCfgObj,
    };
    FlexCanDrv_Configure(&mcu.flexCanDrv0, &flexCanCfg);

    /* Enable dbc_comm instance */
    DbcComm_ParamsType dbcCommParams;
    dbcCommParams.runFreq_kHz = 1.0;
    dbcCommParams.sendCanMsg  = DbcComm_SendCanMsgImpl;
    DbcCommUser_Init(&dbcComm, &dbcCommParams);
    DbcComm_EnableRx(&dbcComm, DBCCOMM_NODE_0, true);
    DbcComm_EnableTx(&dbcComm, DBCCOMM_NODE_0, true);

    /* Timer */
    uint32_t coreFreq;
    while(false == ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &coreFreq))
    {
        ;
    }
    SysTick_Config((uint32_t)(coreFreq / 1000));  // 1ms
    IrqDrv_EnableIrq(SysTick_IRQn);

    /* Enable global interrupt */
    IrqDrv_EnableGlobalInterrupt();

    /* Forever loop */
    for(;;)
    {
    }
}

void SysTick_Handler()
{
    /* Polling */
    FlexCanDrv_MsgObjType rxMsgObj;
    /* check if new standard CAN Rx message available */
    uint8_t bufferIndex = 0;
    for(bufferIndex = MESSAGE1_BUF_ID; bufferIndex < MESSAGE1_BUF_ID + MESSAGE1_BUF_LEN; ++bufferIndex)
    {
        rxMsgObj.msgBufId = bufferIndex;
        if(FlexCanDrv_GetMsgObjFlag(&mcu.flexCanDrv0, rxMsgObj.msgBufId))
        {
            /* Get the new message data */
            FlexCanDrv_GetRxMsg(&mcu.flexCanDrv0, &rxMsgObj);
            /* Clear new message available flag */
            FlexCanDrv_ClearMsgObjFlag(&mcu.flexCanDrv0, rxMsgObj.msgBufId);

            /* Parse the message */
            DbcComm_CanMsgType msg = CAN_MSG_DEFAULT;
            msg.id    = rxMsgObj.msgId;
            uint8_t i = 0;
            for(i = 0; i < 8; i++)
            {
                msg.data[i] = rxMsgObj.data[i];
            }
            DbcComm_ReceiveCanMsg(&dbcComm, DBCCOMM_NODE_0, &msg);
        }
    }

    /* Main process of DBC_COMM */
    DbcComm_Run(&dbcComm);
}
