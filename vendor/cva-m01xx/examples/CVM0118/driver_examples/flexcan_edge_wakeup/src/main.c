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

/*! \brief FlexCan edge (recessive to dominant) wake-up from STOP mode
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
    CAN_MSGOBJ_NUM,
} can_MsgObj_t;

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

const FlexCanDrv_MsgCfgType msgCfgObj[CAN_MSGOBJ_NUM] = {
    {CAN_MSGOBJ_TEST_STD_RX, 1, 0x3F0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, false, false, 0xffffffff}, /* CAN_MSGOBJ_TEST_STD_RX */
    {CAN_MSGOBJ_TEST_STD_TX, 1, 0x3F1, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, false, false, 0xffffffff}, /* CAN_MSGOBJ_TEST_STD_TX */
};

uint8_t edgeWakeupSts = 0;

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);
static void Can_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief FlexCan ORed interrupt handler
 *
 *  \param[in] none
 *
 */
void CAN_ORed_Handler()
{
    if(FlexCanReg_GetEdgeWakeIntFlag(mcu.flexCanDrv.flexCanReg))
    {
        /* exit from FlexCan low power mode */
        FlexCanDrv_ExitLowPwrMode(&mcu.flexCanDrv, FLEXCANDRV_LOWPWRMODE_STOP);
        /* clear edge wakeup interrupt flag */
        FlexCanReg_ClearEdgeWakeIntFlag(mcu.flexCanDrv.flexCanReg);

        edgeWakeupSts = 1;
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    FlexCanDrv_MsgObjType txMsgObj, stdRxMsgObj;
    static uint8_t        var = 0;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* CAN init */
    Can_Init();

    /* enter FlexCan low power state */
    FlexCanDrv_EnterLowPwrMode(&(mcu.flexCanDrv), FLEXCANDRV_LOWPWRMODE_STOP);

    PowerDrv_SetPowerMode(&mcu.powerDrv, POWERDRV_POWER_MODE_STOP);

    while(1)
    {
        uint16_t i = 0;

        /* wait until edge wakeup occurred */
        /* polyspace-begin DEFECT:DEAD_CODE [ Justified: low ] "this if condition use the
           status updated in wakeup interrupt handler, hence not a case of dead code " */
        if(edgeWakeupSts)
        {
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
            stdRxMsgObj.msgBufId = CAN_MSGOBJ_TEST_STD_RX;
            if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &stdRxMsgObj))
            {
               /* get the new message data */
               FlexCanDrv_GetRxMsg(&(mcu.flexCanDrv), &stdRxMsgObj);
               /* clear new message available flag */
               FlexCanDrv_ClearMsgObjFlag(&(mcu.flexCanDrv), &stdRxMsgObj);
             }
        }
        /* polyspace-end DEFECT:DEAD_CODE */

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
    flexCanCfg.msgNum                    = CAN_MSGOBJ_NUM;
    flexCanCfg.msgCfg                    = msgCfgObj;
    flexCanCfg.clkSrc                    = FLEXCANDRV_CLKSRC_CHICLK;
    flexCanCfg.edgeWkupEnable            = 1;

    /* initialize CAN module */
    FlexCanDrv_Configure(&(mcu.flexCanDrv), &flexCanCfg);

    /* enable CAN edge wakeup interrupt */
    NVIC_EnableIRQ(CAN_ORed_IRQn);
}
