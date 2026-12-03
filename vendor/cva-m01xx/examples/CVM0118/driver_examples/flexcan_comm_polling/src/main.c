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

/*! \brief FlexCan communication by polling with 500k(Std baudrate), 2M (FD
 * baudrate), the 1st standard Rx message use mailbox Rx individual mask feature,
 * and also use multiple message buffer to buffer the Tx or Rx messages
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define CAN_STD_RX_MSG_BUF_ID  (0)
#define CAN_STD_RX_MSG_BUF_LEN (1)

#define CAN_STD_TX_MSG_BUF_ID  (1)
#define CAN_STD_TX_MSG_BUF_LEN (2)

#define CAN_FD_RX_MSG_BUF_ID   (3)
#define CAN_FD_RX_MSG_BUF_LEN  (4)

#define CAN_FD_TX_MSG_BUF_ID   (7)
#define CAN_FD_TX_MSG_BUF_LEN  (1)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum
{
    CAN_MSGOBJ_TEST_STD_RX,
    CAN_MSGOBJ_TEST_STD_TX,
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    CAN_MSGOBJ_TEST_FD_RX,
    CAN_MSGOBJ_TEST_FD_TX,
#endif
    CAN_MSGOBJ_NUM,
} can_MsgObj_t;

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

const FlexCanDrv_MsgCfgType msgCfgObj[CAN_MSGOBJ_NUM] = {
/* Mask the lowest 4 bit in 11-bit message ID, therefore this message buffer can receive message 0x3F0 - 0x3FF */
  {CAN_STD_RX_MSG_BUF_ID, CAN_STD_RX_MSG_BUF_LEN, 0x3F0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8,  false, false, 0xffffffff & ((~0x0000000fu) << 18)}, /* CAN_MSGOBJ_TEST_STD_RX */
  {CAN_STD_TX_MSG_BUF_ID, CAN_STD_TX_MSG_BUF_LEN, 0x3F1, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8,  false, false, 0xffffffff                         }, /* CAN_MSGOBJ_TEST_STD_TX */
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
  {CAN_FD_RX_MSG_BUF_ID,  CAN_FD_RX_MSG_BUF_LEN,  0x1AD, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_64, true,  false, 0xffffffff                         }, /* CAN_MSGOBJ_TEST_FD_RX */
  {CAN_FD_TX_MSG_BUF_ID,  CAN_FD_TX_MSG_BUF_LEN,  0x1AE, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_64, true,  false, 0xffffffff                         }, /* CAN_MSGOBJ_TEST_FD_TX */
#endif
};

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Can_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    FlexCanDrv_MsgObjType txMsgObj, stdRxMsgObj;
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    uint8_t        index = 0;
    FlexCanDrv_MsgObjType FdRxMsgObj[CAN_FD_RX_MSG_BUF_LEN];
#endif

    static uint8_t msgRxCnt[2] = {0, 0};

    static uint8_t var = 0;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* CAN init */
    Can_Init();

    while(1)
    {
        uint16_t i;

        for(i = 0; i < 64; i++)
        {
            txMsgObj.data[i] = var;
        }
        var++;

        /* traverse all Tx message buffers and transmit the user required messages */
        for(i = CAN_STD_TX_MSG_BUF_ID; i < CAN_STD_TX_MSG_BUF_ID + CAN_STD_TX_MSG_BUF_LEN; i++)
        {
            /* load new data in standard CAN Tx message */
            txMsgObj.msgBufId = i;
            FlexCanDrv_SetTxMsg(&(mcu.flexCanDrv), &txMsgObj);
            /* transmit standard CAN Tx message */
            FlexCanDrv_TransmitMsg(&(mcu.flexCanDrv), &txMsgObj);
        }

        /* check if new standard CAN Rx message available */
        stdRxMsgObj.msgBufId = CAN_MSGOBJ_TEST_STD_RX;
        if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &stdRxMsgObj))
        {
            /* get the new message data */
            FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &stdRxMsgObj);
            /* clear new message available flag */
            FlexCanDrv_ClearMsgObjFlag(&(mcu.flexCanDrv), &stdRxMsgObj);
            msgRxCnt[1]++;
        }


#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
        /* load new data in FD CAN Tx message */
        txMsgObj.msgBufId = CAN_FD_TX_MSG_BUF_ID;
        FlexCanDrv_SetTxMsg(&(mcu.flexCanDrv), &txMsgObj);
        /* transmit FD CAN Tx message */
        FlexCanDrv_TransmitMsg(&(mcu.flexCanDrv), &txMsgObj);

        /* traverse all Rx message buffers read messages if available */
        for(i = CAN_FD_RX_MSG_BUF_ID; i < CAN_FD_RX_MSG_BUF_ID + CAN_FD_RX_MSG_BUF_LEN; i++)
        {
            index = i - CAN_FD_RX_MSG_BUF_ID;
            /* check if new FD CAN Rx message available */
            FdRxMsgObj[index].msgBufId = i;
            if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &FdRxMsgObj[index]))
            {
                /* get the new message data */
                FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &FdRxMsgObj[index]);
                /* clear new message available flag */
                FlexCanDrv_ClearMsgObjFlag(&(mcu.flexCanDrv), &FdRxMsgObj[index]);
                msgRxCnt[0]++;
            }
        }
#endif

        /* wait for some time */
        for(i = 0; i < 10000; i++)
        {
            ;
        }
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable PORT clock */
    clockConfig.gating = true;
    clockConfig.div    = 1;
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

    /* get CAN controller default configuration */
    FlexCanDrv_GetDefaultCfg(&flexCanCfg);

    flexCanCfg.bitTiming.prescalerDiv      = 10;
    flexCanCfg.bitTiming.propSeg           = 6;
    flexCanCfg.bitTiming.phaseSeg1         = 5;
    flexCanCfg.bitTiming.phaseSeg2         = 4;
    flexCanCfg.bitTiming.resyncJumpWidth   = 2;
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    flexCanCfg.fdBitTiming.prescalerDiv    = 4;
    flexCanCfg.fdBitTiming.propSeg         = 4;
    flexCanCfg.fdBitTiming.phaseSeg1       = 3;
    flexCanCfg.fdBitTiming.phaseSeg2       = 2;
    flexCanCfg.fdBitTiming.resyncJumpWidth = 2;
    flexCanCfg.fdEnable                    = 1;
    flexCanCfg.msgBufDataLenSel            = FLEXCANDRV_MB_SIZE_BYTE_64;
#endif
    flexCanCfg.individualMaskEnable        = 1;
    flexCanCfg.clkSrc                      = FLEXCANDRV_CLKSRC_CHICLK;
    flexCanCfg.msgNum                      = CAN_MSGOBJ_NUM;
    flexCanCfg.msgCfg                      = msgCfgObj;

    /* initialize CAN module */
    FlexCanDrv_Configure(&(mcu.flexCanDrv), &flexCanCfg);
}
