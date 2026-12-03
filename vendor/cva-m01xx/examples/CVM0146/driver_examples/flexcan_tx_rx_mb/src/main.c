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

/*! \brief  this example is to show how to use the can, and show the
 * simple example to use tx mb and rx mb 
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
#define CAN_DATA_BUFFER_SIZE (64u)
#define CAN_BUFFER_FIFO_SIZE (32u)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef struct
{
    uint32_t id;
    uint8_t  data[CAN_DATA_BUFFER_SIZE];
    uint8_t  len;
    uint16_t timeStamp;
    uint32_t hrTimeStamp;
} FlexCan_FrameStructureType;

typedef struct
{
    FlexCan_FrameStructureType rxMsg[CAN_BUFFER_FIFO_SIZE];
    FlexCan_FrameStructureType txMsg[CAN_BUFFER_FIFO_SIZE];
    uint8_t                    wrIdx;
    uint8_t                    rdIdx;
} FlexCan_DataInfoType;

/*******************************************************************************
 * the globals
 ******************************************************************************/

/* Instance of MCU */
McuType                      mcu;
volatile uint32_t            gSystick1msEvent = 0, gSystick1sEvent = 0, gSystick1msCnt = 0;
FlexCan_DataInfoType         flexCan_DataInfo;
uint32_t                     testIoCnt = 3;
FlexCanDrv_ControllerCfgType flexCanCfg;
FlexCanDrvType* flexCanDrv_DemoObj;

const FlexCanDrv_MsgCfgType msgCfgObj[] = {
    {0,  1, 0x011, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {1,  1, 0x022, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {2,  1, 0x033, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {3,  1, 0x044, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {4,  1, 0x055, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {5,  1, 0x066, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {6,  1, 0x077, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {7,  1, 0x088, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {8,  1, 0x0aa, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {9,  1, 0x0bb, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {10, 1, 0x0cc, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {11, 1, 0x0dd, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {12, 1, 0x0ee, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {13, 1, 0x0ff, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {14, 1, 0x100, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {15, 1, 0x111, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {16, 1, 0x222, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {17, 1, 0x333, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {18, 1, 0x444, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {19, 1, 0x555, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {20, 1, 0x666, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {21, 1, 0x777, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {22, 1, 0x010, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {23, 1, 0x020, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {24, 1, 0x030, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {25, 1, 0x040, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {26, 1, 0x050, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {27, 1, 0x060, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {28, 1, 0x070, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {29, 1, 0x080, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {30, 1, 0x090, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {31, 1, 0x0a0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {32, 1, 0x0b0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},
    {33, 1, 0x0c0, false, FLEXCANDRV_MSGTYPE_RX, DLC_BYTE_8, true, true,  0xFFFFFFFF},

    {34, 1, 0x123, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, true, false, 0         },
    {35, 1, 0x456, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, true, false, 0         },
    {36, 1, 0x789, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, true, false, 0         },
    {37, 1, 0x7FF, false, FLEXCANDRV_MSGTYPE_TX, DLC_BYTE_8, true, false, 0         },
};

/*******************************************************************************
 * the functions
 ******************************************************************************/
void SysTick_Handler(void)
{
    gSystick1msEvent++;
}

void FlexCanDemo_TxRxIsr(void)
{
    uint8_t               i = 0;
    FlexCanDrv_MsgObjType msgObj;

    for(i = 0; i < flexCanCfg.msgNum; i++)
    {
        msgObj.msgBufId = i;

        if(FlexCanDrv_GetMsgObjFlag(flexCanDrv_DemoObj, msgObj.msgBufId))
        {
            if(flexCanCfg.msgCfg[i].msgType == FLEXCANDRV_MSGTYPE_RX)
            {
                /* clear message buffer interrupt flag */
                FlexCanDrv_ClearMsgObjFlag(flexCanDrv_DemoObj, msgObj.msgBufId);

                /* get the new message data */
                FlexCanDrv_GetRxMsg(flexCanDrv_DemoObj, &msgObj);

                memcpy(flexCan_DataInfo.rxMsg[flexCan_DataInfo.wrIdx].data, msgObj.data, msgObj.dlc);
                flexCan_DataInfo.rxMsg[flexCan_DataInfo.wrIdx].id  = msgObj.msgId;
                flexCan_DataInfo.rxMsg[flexCan_DataInfo.wrIdx].len = msgObj.dlc;
                flexCan_DataInfo.wrIdx++;
                if(flexCan_DataInfo.wrIdx >= CAN_BUFFER_FIFO_SIZE)
                {
                    flexCan_DataInfo.wrIdx = 0;
                }
            }
            else
            {
                /* clear message buffer interrupt flag */
                FlexCanDrv_ClearMsgObjFlag(flexCanDrv_DemoObj, msgObj.msgBufId);
            }
        }
    }
}

void CAN0_ORed_0_15_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

void CAN0_ORed_16_31_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

void CAN0_ORed_32_47_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

void CAN0_ORed_48_63_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

void CAN0_ORed_64_79_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

void CAN0_ORed_80_95_MB_Handler(void)
{
    FlexCanDemo_TxRxIsr();
}

bool FlexCanDemo_ReadoutMsg(FlexCan_FrameStructureType* pRxMsgObj)
{
    bool ret = false;

    if(flexCan_DataInfo.wrIdx != flexCan_DataInfo.rdIdx)
    {
        memcpy(pRxMsgObj, &flexCan_DataInfo.rxMsg[flexCan_DataInfo.rdIdx], sizeof(FlexCan_FrameStructureType));
        flexCan_DataInfo.rdIdx++;
        if(flexCan_DataInfo.rdIdx >= CAN_BUFFER_FIFO_SIZE)
        {
            flexCan_DataInfo.rdIdx = 0;
        }

        ret = true;
    }

    return ret;
}

void FlexCanDemo_TxMessage(uint8_t msgIdx, const uint8_t* pData, const uint8_t size)
{
    FlexCanDrv_MsgObjType txMsgObj;

    txMsgObj.msgBufId = flexCanCfg.msgCfg[msgIdx].msgBufId;
    txMsgObj.dlc      = size;
    txMsgObj.msgId    = flexCanCfg.msgCfg[msgIdx].msgId;
    memcpy(&txMsgObj.data[0], pData, size);

    FlexCanDrv_SetTxMsg(flexCanDrv_DemoObj, &txMsgObj);
    /* transmit standard CAN Tx message */
    FlexCanDrv_TransmitMsg(flexCanDrv_DemoObj, &txMsgObj);
}

void FlexCanDemo_Init(void)
{
    uint32_t busClockFreq = 0;

    flexCanDrv_DemoObj = &mcu.flexCanDrv0;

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

    flexCanCfg.clkSrc               = FLEXCANDRV_CLKSRC_CHICLK;
    flexCanCfg.fdEnable             = 1;
    flexCanCfg.fdISOEnable          = 1;
    flexCanCfg.enhancefifoEnable    = false;
    flexCanCfg.msgBufDataLenSel     = FLEXCANDRV_MB_SIZE_BYTE_8;
    flexCanCfg.individualMaskEnable = true;

    if(flexCanCfg.clkSrc == FLEXCANDRV_CLKSRC_CHICLK)
    {
        ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_APB, &busClockFreq);
    }
    else
    {
        ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SOSC_DIV2, &busClockFreq);
    }

    FlexCanDrv_BitTimingCalc(&flexCanCfg.fdBitTiming,
                             busClockFreq, /* module clock source: 16M */
                             2000000,      /* baudrate: 2M */
                             7500,         /* sample point: 75% */
                             2000,         /* SJW: 20% */
                             1);           /* FD bit timing */
    FlexCanDrv_BitTimingCalc(&flexCanCfg.bitTiming,
                             busClockFreq, /* module clock source: 16M */
                             500000,       /* baudrate: 500K */
                             7500,         /* sample point: 75% */
                             2500,         /* SJW: 20% */
                             0);           /* classic CAN bit timing */

    /* initialize CAN module */
    FlexCanDrv_Configure(flexCanDrv_DemoObj, &flexCanCfg);

    /* enable all CAN mailbox interrupt */
    IrqDrv_EnableIrq(CAN0_ORed_0_15_MB_IRQn);
    IrqDrv_EnableIrq(CAN0_ORed_16_31_MB_IRQn);
    IrqDrv_EnableIrq(CAN0_ORed_32_47_MB_IRQn);
    IrqDrv_EnableIrq(CAN0_ORed_48_63_MB_IRQn);
    IrqDrv_EnableIrq(CAN0_ORed_64_79_MB_IRQn);
    IrqDrv_EnableIrq(CAN0_ORed_80_95_MB_IRQn);

    IrqDrv_EnableIrq(CAN1_ORed_0_15_MB_IRQn);
    IrqDrv_EnableIrq(CAN1_ORed_16_31_MB_IRQn);
    IrqDrv_EnableIrq(CAN1_ORed_32_47_MB_IRQn);
    IrqDrv_EnableIrq(CAN1_ORed_48_63_MB_IRQn);

    IrqDrv_EnableIrq(CAN2_ORed_0_15_MB_IRQn);
    IrqDrv_EnableIrq(CAN2_ORed_16_31_MB_IRQn);

    IrqDrv_EnableIrq(CAN3_ORed_0_15_MB_IRQn);
    IrqDrv_EnableIrq(CAN3_ORed_16_31_MB_IRQn);
}

int main(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;
    uint32_t                     cpuClockFrequency = 0;
    FlexCan_FrameStructureType rxMsg;

    IrqDrv_DisableGlobalInterrupt();
    /* Initialize all MCU drivers */
    Mcu_Init(&mcu);
    gSystick1msEvent = 0;

    /* Setup the Pll div2 clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PLL_DIV2, &clockConfig);

    /* Enable the gating and set LPO_128k as LPIT clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL_DIV2;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_LPIT, &clockConfig);

    /* Enable the gating and set PLL as DMA&DMAMUX clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_PLL;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_DMA_MUX, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    clockConfig.div    = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* Set system tick clock, 1ms event */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &cpuClockFrequency);
    SysTick_Config(cpuClockFrequency / 1000u);
    IrqDrv_EnableIrq(SysTick_IRQn);

    memset(&flexCan_DataInfo, 0, sizeof(flexCan_DataInfo));
    memset(&flexCanCfg, 0, sizeof(flexCanCfg));

    /* get CAN controller default configuration */
    FlexCanDrv_GetDefaultCfg(&flexCanCfg);

    flexCanCfg.msgNum = sizeof(msgCfgObj) / sizeof(FlexCanDrv_MsgCfgType);
    flexCanCfg.msgCfg = msgCfgObj;

    FlexCanDemo_Init();

    IrqDrv_EnableGlobalInterrupt();

    /* forever loop */
    for(;;)
    {
        if(gSystick1msEvent > 0u)
        {
            IrqDrv_DisableGlobalInterrupt();
            gSystick1msEvent--;
            gSystick1msCnt++;
            if(gSystick1msCnt >= 1000u)
            {
                gSystick1msCnt = 0;
                gSystick1sEvent++;
            }
            IrqDrv_EnableGlobalInterrupt();

            /* Handler user routine */

            if(gSystick1sEvent != 0u)
            {
                gSystick1sEvent = 0;
            }

            if(FlexCanDemo_ReadoutMsg(&rxMsg) == true)
            {
                FlexCan_FrameStructureType txMsg;

                txMsg.len     = 8;
                txMsg.data[0] = ((rxMsg.id >> 8) & 0xFF);
                txMsg.data[1] = ((rxMsg.id >> 0) & 0xFF);
                txMsg.data[2] = rxMsg.data[0];
                txMsg.data[3] = rxMsg.data[1];
                txMsg.data[4] = rxMsg.data[2];
                txMsg.data[5] = rxMsg.data[2];
                txMsg.data[6] = rxMsg.data[3];
                txMsg.data[7] = rxMsg.data[4];

                if(rxMsg.id < 0x100)
                {
                    FlexCanDrv_EnableMsgObjInterrupt(flexCanDrv_DemoObj, 34);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 35);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 36);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 37);

                    FlexCanDemo_TxMessage(34, (const uint8_t*)&txMsg.data, txMsg.len);
                }
                else if(rxMsg.id < 0x200)
                {
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 34);
                    FlexCanDrv_EnableMsgObjInterrupt(flexCanDrv_DemoObj, 35);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 36);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 37);
                    FlexCanDemo_TxMessage(35, (const uint8_t*)&txMsg.data, txMsg.len);
                }
                else if(rxMsg.id < 0x400)
                {
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 34);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 35);
                    FlexCanDrv_EnableMsgObjInterrupt(flexCanDrv_DemoObj, 36);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 37);
                    FlexCanDemo_TxMessage(36, (const uint8_t*)&txMsg.data, txMsg.len);
                }
                else if(rxMsg.id < 0x800)
                {
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 34);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 35);
                    FlexCanDrv_DisableMsgObjInterrupt(flexCanDrv_DemoObj, 36);
                    FlexCanDrv_EnableMsgObjInterrupt(flexCanDrv_DemoObj, 37);
                    FlexCanDemo_TxMessage(37, (const uint8_t*)&txMsg.data, txMsg.len);
                }
            }
        }
    }
}

