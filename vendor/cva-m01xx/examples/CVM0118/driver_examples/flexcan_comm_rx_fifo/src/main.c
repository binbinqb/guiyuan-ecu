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

/*! \brief FlexCan communication by Rx FIFO with 500k(Std baudrate)
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define RX_FIFO_MSG_AVAILABLE_MB_INDEX (5)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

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
    FlexCanDrv_MsgObjType msgObj, tempMsgObj;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* CAN init */
    Can_Init();

    while(1)
    {
        uint16_t i = 0;

        /* check Rx FIFO message available flag */
        tempMsgObj.msgBufId = RX_FIFO_MSG_AVAILABLE_MB_INDEX;
        if(FlexCanDrv_GetMsgObjFlag(&(mcu.flexCanDrv), &tempMsgObj))
        {
            FlexCanDrv_GetRxFifoMsg(&(mcu.flexCanDrv), &msgObj);
        }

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
    flexCanCfg.fifoEnable                = 1;
    flexCanCfg.rxFifoGlobalMask          = 0;
    flexCanCfg.clkSrc                    = FLEXCANDRV_CLKSRC_CHICLK;

    /* initialize CAN module */
    FlexCanDrv_Configure(&(mcu.flexCanDrv), &flexCanCfg);
}
