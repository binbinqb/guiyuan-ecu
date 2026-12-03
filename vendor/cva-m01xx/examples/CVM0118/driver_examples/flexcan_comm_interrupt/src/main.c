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

/*! \brief FlexCan communication by inetrrupt with 500k(Std baudrate), 2M (FD
 * baudrate)
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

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
    {CAN_MSGOBJ_TEST_STD_RX, 1, 0x3F0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8,  false, true, 0}, /* CAN_MSGOBJ_TEST_STD_RX */
    {CAN_MSGOBJ_TEST_STD_TX, 1, 0x3F1, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8,  false, true, 0}, /* CAN_MSGOBJ_TEST_STD_TX */
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    {CAN_MSGOBJ_TEST_FD_RX,  1, 0x1AD, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_64, true,  true, 0}, /* CAN_MSGOBJ_TEST_FD_RX */
    {CAN_MSGOBJ_TEST_FD_TX,  1, 0x1AE, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_64, true,  true, 0}, /* CAN_MSGOBJ_TEST_FD_TX */
#endif
};

volatile uint8_t msgIntSts[CAN_MSGOBJ_NUM];
uint8_t errorIntSts;
uint8_t busoffIntSts;
/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Can_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief dummy application specific busoff handler
 *  \param[in] none
 *  \return none
 */
void DummyBusoffHandler(void)
{
    busoffIntSts += 1;
}

/*! \brief dummy application specific error handler
 *  \param[in] none
 *  \return none
 */
void DummyErrorHandler(void)
{
    errorIntSts += 1;
}

void CAN_ORed_Handler()
{
    if(FlexCanReg_GetBusoffIntFlag(mcu.flexCanDrv.flexCanReg))
    {
        FlexCanReg_ClearBusoffIntFlag(mcu.flexCanDrv.flexCanReg);
        DummyBusoffHandler();
    }
    if(FlexCanReg_GetErrIntFlag(mcu.flexCanDrv.flexCanReg))
    {
        FlexCanReg_ClearErrIntFlag(mcu.flexCanDrv.flexCanReg);
        DummyErrorHandler();
    }
}

/*! \brief CAN message buffer 0 - 31 interrupt handler
 * \param[in] none
 * return none
 */
void CAN_ORed_0_31_MB_Handler()
{
    FlexCanDrv_MsgObjType msgObj;
    uint8_t               i = 0;

    for(i = 0; i < CAN_MSGOBJ_NUM; i++)
    {
        msgObj.msgBufId = i;

        if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &msgObj))
        {
            /* clear message buffer interrupt flag */
            FlexCanDrv_ClearMsgObjFlag(&(mcu.flexCanDrv), &msgObj);
            /* set interrupt status */
            msgIntSts[i] += 1;
        }
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    FlexCanDrv_MsgObjType txMsgObj, rxMsgObj2;

#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    FlexCanDrv_MsgObjType rxMsgObj1;
#endif


    static uint8_t var = 0;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* CAN init */
    Can_Init();

    while(1)
    {
        uint16_t i = 0;

        for(i = 0; i < 64; i++)
        {
            txMsgObj.data[i] = var;
        }
        var++;

        /* load new data in standard CAN Tx message */
        txMsgObj.msgBufId = CAN_MSGOBJ_TEST_STD_TX;
        FlexCanDrv_SetTxMsg(&(mcu.flexCanDrv), &txMsgObj);
        /* transmit standard CAN Tx message */
        FlexCanDrv_TransmitMsg(&(mcu.flexCanDrv), &txMsgObj);

        /* check if new standard CAN Rx message available */
        rxMsgObj2.msgBufId = CAN_MSGOBJ_TEST_STD_RX;
        if(msgIntSts[rxMsgObj2.msgBufId] != 0)
        {
            /* get the new message data */
            FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &rxMsgObj2);
            /* clear message interrupt status */
            msgIntSts[rxMsgObj2.msgBufId] = 0;
        }

#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
        /* load new data in FD CAN Tx message */
        txMsgObj.msgBufId = CAN_MSGOBJ_TEST_FD_TX;
        FlexCanDrv_SetTxMsg(&(mcu.flexCanDrv), &txMsgObj);
        /* transmit FD CAN Tx message */
        FlexCanDrv_TransmitMsg(&(mcu.flexCanDrv), &txMsgObj);

        /* check if new FD CAN Rx message available */
        rxMsgObj1.msgBufId = CAN_MSGOBJ_TEST_FD_RX;

        if(msgIntSts[rxMsgObj1.msgBufId] != 0)
        {
            /* get the new message data */
            FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &rxMsgObj1);
            /* clear message interrupt status */
            msgIntSts[rxMsgObj1.msgBufId] = 0;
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

    flexCanCfg.bitTiming.prescalerDiv    = 10;
    flexCanCfg.bitTiming.propSeg         = 6;
    flexCanCfg.bitTiming.phaseSeg1       = 5;
    flexCanCfg.bitTiming.phaseSeg2       = 4;
    flexCanCfg.bitTiming.resyncJumpWidth = 2;
#if FEATURE_CAN_FD_INSTANCE_NUM == 1 && FEATURE_CAN_2_0_INSTANCE_NUM == 0
    flexCanCfg.fdBitTiming.prescalerDiv    = 4;
    flexCanCfg.fdBitTiming.propSeg         = 4;
    flexCanCfg.fdBitTiming.phaseSeg1       = 3;
    flexCanCfg.fdBitTiming.phaseSeg2       = 2;
    flexCanCfg.fdBitTiming.resyncJumpWidth = 2;
    flexCanCfg.fdEnable                    = 1;
    flexCanCfg.msgBufDataLenSel            = FLEXCANDRV_MB_SIZE_BYTE_64;
#endif
    flexCanCfg.clkSrc          = FLEXCANDRV_CLKSRC_CHICLK;
    flexCanCfg.busoffIntEnable = 1;
    flexCanCfg.errorIntEnable  = 1;
    flexCanCfg.msgNum          = CAN_MSGOBJ_NUM;
    flexCanCfg.msgCfg          = msgCfgObj;

    /* initialize CAN module */
    FlexCanDrv_Configure(&(mcu.flexCanDrv), &flexCanCfg);

    /* enable CAN maibox 0 - 15 interrupt */
    NVIC_EnableIRQ(CAN_ORed_0_31_MB_IRQn);
    /* enable CAN ORed (busoff, error, ...) interrupt */
    NVIC_EnableIRQ(CAN_ORed_IRQn);
}
