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
#include "mcu.h"
#include "../lin_type.h"
#include "lin_driver.h"
#include "../lin_cfg.h"
#include "lin_if.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
/* Define the break field level signal */
#define LINDRV_BREAK_PATTERN (0x00)

/* Define the sync field level signal */
#define LINDRV_SYNC_PATTERN  (0x55)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef void (*pLinDrv_SmProc_FuncPtr)(uint8_t channelIdx, uint8_t data);
static void    LinDrv_IdleStateProc(uint8_t channelIdx, uint8_t data);
static void    LinDrv_TxRxHeaderStateProc(uint8_t channelIdx, uint8_t data);
static void    LinDrv_TxRxDataStateProc(uint8_t channelIdx, uint8_t data);
extern McuType mcu;

typedef struct
{
    uint8_t instanceIdx;
    UartDrvType *uartDrvInstance;
} LinDrv_InstanceType;

LinDrv_InstanceType sLinDrv_Instance[] = {
#if LINCFG_CH0_USED == LINCFG_CH_ACTIVE
    {0, &mcu.uartDrv0},
#endif

#if LINCFG_CH1_USED == LINCFG_CH_ACTIVE
    {1, &mcu.uartDrv1},
#endif

#if LINCFG_CH2_USED == LINCFG_CH_ACTIVE
    {2, &mcu.uartDrv2},
#endif

#if LINCFG_CH3_USED == LINCFG_CH_ACTIVE
    {3, &mcu.uartDrv3}
#endif
};

/*******************************************************************************
 * the globals
 ******************************************************************************/

static LinDrv_ChannelInfoType sLinDrv_ChannelInfo[LINCFG_CH_NUM];

const pLinDrv_SmProc_FuncPtr linDrv_SmFuncTbl[] = {
    LinDrv_IdleStateProc,
    LinDrv_TxRxHeaderStateProc,
    LinDrv_TxRxDataStateProc};

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief Calculate the checksum about the tx or rx payload
 *
 * This function execute the action of calculate about payload
 *
 * \param[in] checkSumType: checksum type
 * \param[in] pid: protected id 
 * \param[in] sduPtr: the pointer of the payload
 * \param[in] dataLen: the length of payload 
 * \return: the result of calculation
 */
uint8_t LinDrv_CalculateChecksum(Lin_CheckSumType checkSumType, uint8_t pid, const uint8_t *sduPtr, uint8_t dataLen)
{
    uint16_t tCheckSum = 0;
    uint8_t  i         = 0;

    if(checkSumType == LIN_CHECKSUM_ENHANCED)
    {
        tCheckSum = pid;
    }

    for(i = 0; i < dataLen; i++)
    {
        tCheckSum += sduPtr[i];
        if(tCheckSum > 0xFF)
        {
            tCheckSum -= 0xFF;
        }
    }

    return (uint8_t)((~tCheckSum) & 0xFF);
}

/*! \brief Send the signla of wakeup
 *
 * This function execute the transmition of wake-up signal
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: void
 */
void LinDrv_SendWakeUpSignal(uint8_t channelIdx)
{
    UartDrv_DeInit(sLinDrv_ChannelInfo[channelIdx].phyObj);
    switch(sLinDrv_ChannelInfo[channelIdx].instanceIdx)
    {
    case LINCFG_CH_IDX_0:
        PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_AS_GPIO);
        PinsDrv_SetPinDirection(&mcu.ptc, 3, 1);
        PinsDrv_SetPullSel(&mcu.ptc, 3, PINSDRV_INTERNAL_PULL_UP);
        PinsDrv_WritePin(&mcu.ptc, 3, 0);
        break;

    case LINCFG_CH_IDX_1:
        break;

    case LINCFG_CH_IDX_2:
        break;

    case LINCFG_CH_IDX_3:
        break;

    default:
        break;
    }
}

/*! \brief Get the signal of wake-up
 *
 * This function execute to get the signal of wake-up
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: true: wake-up signal is valid
 *          false: wake-up signal is invalid
 */
bool LinDrv_GetWakeupSignal(uint8_t channelIdx)
{
    bool ret = false;

    switch(sLinDrv_ChannelInfo[channelIdx].instanceIdx)
    {
    case LINCFG_CH_IDX_0:
        if(PinsDrv_ReadPin(&mcu.ptc, 2) == 0u)
        {
            ret = true;
        }
        break;

    case LINCFG_CH_IDX_1:
        break;

    case LINCFG_CH_IDX_2:
        break;

    case LINCFG_CH_IDX_3:
        break;

    default:
        break;
    }

    return ret;
}

/*! \brief Reset the lin module
 *
 * This function execute to reset the lin module, be called when lin transfer is timeout
 *
 * \param[in] channelIdx:  which physical channel of lin to be selected
 * \return: void
 */
void LinDrv_Reset(uint8_t channelIdx)
{
    if(sLinDrv_ChannelInfo[channelIdx].initialed == true)
    {
        /* Clear tx&rx fifo */
        UartReg_FlushTxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);
        UartReg_FlushRxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);

        UartReg_EnableLineBreakDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
#if LINCFG_AUTO_SYNC_EN == 0u
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#else
        UartReg_EnableLineBaudrateAutoDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#endif
        /* No matter node is a slave or master */
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);

        /* ready to header transmit or receive prepare */
        sLinDrv_ChannelInfo[channelIdx].state.busMainState = LIN_BUS_MAIN_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].state.busSubState  = LIN_BUS_SUB_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
        sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx = 0;
    }
}

/*! \brief Lin module initialize 
 *
 * This function execute to initialize the lin module 
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] nodeType: select the node is used as slave or master 
 * \return: void
 */
void LinDrv_Init(uint8_t channelIdx, Lin_NodeType nodeType)
{
    UartDrv_InitCfgType tempInitConfig;
    uint32_t            busClockFreq = 0;

    memset(&sLinDrv_ChannelInfo[channelIdx], 0, sizeof(LinDrv_ChannelInfoType));

    sLinDrv_ChannelInfo[channelIdx].instanceIdx = sLinDrv_Instance[channelIdx].instanceIdx;

    /* Notice: according to the actual usage to config the port setting */
    switch(sLinDrv_ChannelInfo[channelIdx].instanceIdx)
    {
    case LINCFG_CH_IDX_0:
        PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_ALT4); /* Uart rx */
        PinsDrv_SetMuxModeSel(&mcu.ptc, 3, PINSDRV_MUX_ALT4); /* Uart tx */

        PinsDrv_SetMuxModeSel(&mcu.ptc, 13, PINSDRV_MUX_AS_GPIO); /* LIN module control */
        PinsDrv_SetPinDirection(&mcu.ptc, 13, 1);                 /* set to output */
        PinsDrv_WritePin(&mcu.ptc, 13, 1);
        break;

    case LINCFG_CH_IDX_1:
        break;

    case LINCFG_CH_IDX_2:
        break;

    case LINCFG_CH_IDX_3:
        break;

    default:
        break;
    }

    sLinDrv_ChannelInfo[channelIdx].phyObj   = sLinDrv_Instance[channelIdx].uartDrvInstance;
    sLinDrv_ChannelInfo[channelIdx].nodeType = nodeType;

    UartDrv_GetDefaultConfig(&tempInitConfig);
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &busClockFreq);

    tempInitConfig.basicParameters.busClockFreq = busClockFreq;
    tempInitConfig.basicParameters.baudRate     = LINCFG_BAUDRATE;
    tempInitConfig.extendFeatures.cosplayer     = UARTDRV_COSPLAY_LIN;

    UartDrv_SetConfig(sLinDrv_ChannelInfo[channelIdx].phyObj, &tempInitConfig);

    UartReg_EnableModule(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, false);
    UartReg_SetTxWater(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, 0);
    UartReg_SetRxWater(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, 0);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_EMPTY, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_OVERFLOW, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_COMPLETE, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_SYNC_BREAK, true);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_UNDERFLOW, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_TIMEOUT, false);
    if(nodeType == LIN_NODE_IS_SLAVE)
    {
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
    }
    else
    {
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, false);
    }

    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_IDLE, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_CTS, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_ERR_PARITY, false);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_FULL, true);

    UartReg_EnableLineBreakDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);

#if LINCFG_AUTO_SYNC_EN == 0u
#else
    UartReg_EnableLineBaudrateAutoDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
#endif
    /* Err interrupt configuration */
    /* One of the frame err or noise err or over run err */
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_ERR_FRAME | UARTDRV_ISR_SRC_ERR_NOISE | UARTDRV_ISR_SRC_ERR_OVER_RUN, false);
    UartReg_EnableModule(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_ERR_ALL, true);

    switch(sLinDrv_ChannelInfo[channelIdx].instanceIdx)
    {
    case LINCFG_CH_IDX_0:
        IrqDrv_EnableIrq(UART0_RxTx_IRQn);
        sLinDrv_ChannelInfo[channelIdx].initialed = true;
        break;

    case LINCFG_CH_IDX_1:
        IrqDrv_EnableIrq(UART1_RxTx_IRQn);
        sLinDrv_ChannelInfo[channelIdx].initialed = true;
        break;

    case LINCFG_CH_IDX_2:
        IrqDrv_EnableIrq(UART2_RxTx_IRQn);
        sLinDrv_ChannelInfo[channelIdx].initialed = true;
        break;

    case LINCFG_CH_IDX_3:
        IrqDrv_EnableIrq(UART3_RxTx_IRQn);
        sLinDrv_ChannelInfo[channelIdx].initialed = true;
        break;

    default:
        break;
    }
}

/*! \brief De-initialize the lin module
 *
 * This function execute to configurate the lin module, 
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: void
 */
void LinDrv_DeInit(uint8_t channelIdx)
{
    /* ready to header transmit or receive prepare */
    sLinDrv_ChannelInfo[channelIdx].state.busMainState = LIN_BUS_MAIN_STATE_IDLE;
    sLinDrv_ChannelInfo[channelIdx].state.busSubState  = LIN_BUS_SUB_STATE_IDLE;
    sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
    sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx = 0;

    UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_ISR_ALL);

    UartDrv_DeInit(sLinDrv_ChannelInfo[channelIdx].phyObj);

    /* Set rx pin as input with pull-up */
    switch(sLinDrv_ChannelInfo[channelIdx].instanceIdx)
    {
    case LINCFG_CH_IDX_0:
        PinsDrv_SetMuxModeSel(&mcu.ptc, 2, PINSDRV_MUX_AS_GPIO);
        PinsDrv_SetPinDirection(&mcu.ptc, 2, 0);
        PinsDrv_SetPullSel(&mcu.ptc, 2, PINSDRV_INTERNAL_PULL_UP);
        break;

    case LINCFG_CH_IDX_1:
        break;

    case LINCFG_CH_IDX_2:
        break;

    case LINCFG_CH_IDX_3:
        break;

    default:
        break;
    }
}

/*! \brief Set the status of operation
 *
 * This function execute to update the status of the current lin channel 
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] opStatusInfo: the status of the operation
 * \return: void
 */
static void LinDrv_SetOperationStatus(uint8_t channelIdx, Lin_OpStatusType opStatusInfo)
{
    LinIf_ErrorIndication(channelIdx, opStatusInfo);

    switch(opStatusInfo)
    {
    case LIN_STATUS_HEADER_BUSY:
    case LIN_STATUS_RX_DATA_BUSY:
    case LIN_STATUS_TX_DATA_BUSY:
        /* Nothing to do */
        break;

    case LIN_STATUS_TX_OK:
        LinIf_TxConfirmation(channelIdx);

        /* ready to header transmit or receive prepare */
        sLinDrv_ChannelInfo[channelIdx].state.busMainState = LIN_BUS_MAIN_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].state.busSubState  = LIN_BUS_SUB_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;

        /* Clear tx&rx fifo */
        UartReg_FlushTxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);
        UartReg_FlushRxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);

        UartReg_EnableLineBreakDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
#if LINCFG_AUTO_SYNC_EN == 0u
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#else
        UartReg_EnableLineBaudrateAutoDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#endif
        /* No matter node is a slave or master */
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
        break;

    case LIN_STATUS_RX_OK:
        LinIf_RxIndication(channelIdx);
        /* ready to header transmit or receive prepare */
        sLinDrv_ChannelInfo[channelIdx].state.busMainState = LIN_BUS_MAIN_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].state.busSubState  = LIN_BUS_SUB_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;

        /* Clear tx&rx fifo */
        UartReg_FlushTxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);
        UartReg_FlushRxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);

        UartReg_EnableLineBreakDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
#if LINCFG_AUTO_SYNC_EN == 0u
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#else
        UartReg_EnableLineBaudrateAutoDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#endif
        /* No matter node is a slave or master */
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
        break;

    default:
        /* ready to header transmit or receive prepare */
        sLinDrv_ChannelInfo[channelIdx].state.busMainState = LIN_BUS_MAIN_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].state.busSubState  = LIN_BUS_SUB_STATE_IDLE;
        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;

        /* Clear tx&rx fifo */
        UartReg_FlushTxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);
        UartReg_FlushRxFifo(sLinDrv_ChannelInfo[channelIdx].phyObj->reg);

        UartReg_EnableLineBreakDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
#if LINCFG_AUTO_SYNC_EN == 0u
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#else
        UartReg_EnableLineBaudrateAutoDetectFeature(sLinDrv_ChannelInfo[channelIdx].phyObj->reg, true);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#endif
        /* No matter node is a slave or master */
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
        break;
    }
}

/*! \brief Set the state of machine  
 *
 * This function execute to switch the state machine of lin driver
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] busMainState: the main state of machine
 * \param[in] busSubState: the sub state of machine
 * \return: void
 */
static void LinDrv_SetState(uint8_t channelIdx, LinDrv_BusMainStateType busMainState, LinDrv_BusSubStateType busSubState)
{
    sLinDrv_ChannelInfo[channelIdx].state.busMainState = busMainState;
    sLinDrv_ChannelInfo[channelIdx].state.busSubState  = busSubState;
}

/*! \brief  The process of idle state machine
 *
 * This function execute to process the idle state 
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] data: the received data from lin hardware
 * \return: void
 */
static void LinDrv_IdleStateProc(uint8_t channelIdx, uint8_t data)
{
    if(sLinDrv_ChannelInfo[channelIdx].nodeType == LIN_NODE_IS_MASTER)
    {
        LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_HEADER, LIN_BUS_SUB_STATE_TX_RX_SYNC);
        LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_HEADER_BUSY);
        UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, LINDRV_SYNC_PATTERN);

        LinIf_TRxIndication(channelIdx);
    }
    else
    {
#if LINCFG_AUTO_SYNC_EN == 0u
        if(data == LINDRV_BREAK_PATTERN)
#else
        if(data == LINDRV_SYNC_PATTERN)
#endif
        {
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_HEADER_BUSY);
            LinIf_TRxIndication(channelIdx);

#if LINCFG_AUTO_SYNC_EN == 0u
            LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_HEADER, LIN_BUS_SUB_STATE_TX_RX_SYNC);
#else
            LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_HEADER, LIN_BUS_SUB_STATE_TX_RX_PID);
#endif
        }
        else
        {
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_BREAK);
        }
    }
}

/*! \brief The process of header state machine
 *
 * This function execute to process the header state
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] data: the received data from lin hardware
 * \return: void
 */
static void LinDrv_TxRxHeaderStateProc(uint8_t channelIdx, uint8_t data)
{
    switch(sLinDrv_ChannelInfo[channelIdx].state.busSubState)
    {
    case LIN_BUS_SUB_STATE_TX_RX_SYNC:
        if(data == LINDRV_SYNC_PATTERN)
        {
            LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_HEADER, LIN_BUS_SUB_STATE_TX_RX_PID);
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_HEADER_BUSY);
            LinIf_TRxIndication(channelIdx);

            if(sLinDrv_ChannelInfo[channelIdx].nodeType == LIN_NODE_IS_MASTER)
            {
                UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->pid);
            }
        }
        else
        {
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_SYNC);
        }
        break;

    case LIN_BUS_SUB_STATE_TX_RX_PID:
        if(sLinDrv_ChannelInfo[channelIdx].nodeType == LIN_NODE_IS_MASTER)
        {
            if(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameCtrl == LIN_FRAME_CTRL_PUBLISH)
            {
                if(data == sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->pid)
                {
                    uint8_t txRestCnt = 0, i = 0, txFreeCnt = 0;

                    if(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen == 0u)
                    {
                        LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_TX_END);
                        LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_TX_OK);

                        LinIf_TRxIndication(channelIdx);
                        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
                        sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx = 0;
                    }
                    else
                    {
                        LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_TX_DATA);
                        LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_TX_DATA_BUSY);

                        LinIf_TRxIndication(channelIdx);
                        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
                        sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx = 0;

                        txRestCnt = sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen - sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx;
                        txFreeCnt = 4u - UartDrv_GetTxCounter(sLinDrv_ChannelInfo[channelIdx].phyObj);
                        if(txRestCnt > txFreeCnt)
                        {
                            for(i = 0; i < txFreeCnt; i++)
                            {
                                /* send data */
                                UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                                sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                            }
                        }
                        else
                        {
                            /* send data */
                            for(i = 0; i < txRestCnt; i++)
                            {
                                /* send data */
                                UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                                sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                            }
                        }
                    }
                }
                else
                {
                    LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_PID);
                }
            }
            else if(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameCtrl == LIN_FRAME_CTRL_SUBSCRIBER)
            {
                LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_RX_DATA);
                LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_RX_DATA_BUSY);

                LinIf_TRxIndication(channelIdx);
                sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
            }
            else
            {
                /* ready to header transmit or receive prepare */
                LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_TX_OK);
            }
        }
        else
        {
            bool ret = false;

            ret = LinIf_HeaderIndication(channelIdx, data, &sLinDrv_ChannelInfo[channelIdx].frame.pduPtr);
            if(ret == true)
            {
                if(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameCtrl == LIN_FRAME_CTRL_PUBLISH)
                {
                    uint8_t txRestCnt = 0, i = 0, txFreeCnt = 0;

                    LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_TX_DATA);
                    LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_TX_DATA_BUSY);
                    LinIf_TRxIndication(channelIdx);

                    sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
                    sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx = 0;

                    txRestCnt = sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen - sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx;
                    txFreeCnt = 4u - UartDrv_GetTxCounter(sLinDrv_ChannelInfo[channelIdx].phyObj);
                    if(txRestCnt > txFreeCnt)
                    {
                        for(i = 0; i < txFreeCnt; i++)
                        {
                            /* send data */
                            UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                            sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                        }
                    }
                    else
                    {
                        /* send data */
                        for(i = 0; i < txRestCnt; i++)
                        {
                            /* send data */
                            UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                            sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                        }
                    }
                }
                else if(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameCtrl == LIN_FRAME_CTRL_SUBSCRIBER)
                {
                    LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_RX_DATA);
                    LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_RX_DATA_BUSY);
                    LinIf_TRxIndication(channelIdx);
                    sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx = 0;
                }
                else
                {
                    /* ready to header transmit or receive prepare */
                    LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_IDLE);
                }
            }
            else
            {
                /* ready to header transmit or receive prepare */
                LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_IDLE);
            }
        }
        break;

    default:
        break;
    }
}

/*! \brief The process of tx&rx data state machine
 *
 * This function execute to process the tx&rx data state
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] data: the received data from lin hardware 
 * \return: void
 */
static void LinDrv_TxRxDataStateProc(uint8_t channelIdx, uint8_t data)
{
    switch(sLinDrv_ChannelInfo[channelIdx].state.busSubState)
    {
    case LIN_BUS_SUB_STATE_RX_DATA:
        if(sLinDrv_ChannelInfo[channelIdx].nodeType == LIN_NODE_IS_MASTER)
        {
            LinIf_TRxIndication(channelIdx);

            if((sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameType == LIN_FRAME_TYPE_EVENT_TRIGGER) && (sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx == 0u))
            {
                /* The first received data is regard as pid in data field when the frame type is an event-trigger frame */
                /* Get the data length from the published node according with pid */
                LinIf_EventFrameDataLenIndication(channelIdx, data, &sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen, LIN_NODE_IS_MASTER);
            }
        }
        else
        {
            if((sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameType == LIN_FRAME_TYPE_EVENT_TRIGGER) && (sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx == 0u))
            {
                /* The first received data is regard as pid in data field when the frame type is an event-trigger frame */
                /* Get the data length from the published node according with pid */
                LinIf_EventFrameDataLenIndication(channelIdx, data, &sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen, LIN_NODE_IS_SLAVE);
            }
        }

        LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_RX_DATA_BUSY);
        sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx] = data;
        sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx++;
        if(sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx >= sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen)
        {
            LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_RX_CHECKSUM);
        }
        break;

    case LIN_BUS_SUB_STATE_RX_CHECKSUM:
        if(sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx >= sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen)
        {
            uint8_t tempCheckSum = 0;

            tempCheckSum = LinDrv_CalculateChecksum(sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->checkSumType,
                                                    sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->pid,
                                                    (const uint8_t *)&sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[0],
                                                    sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen);

            if(data == tempCheckSum)
            {
                LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_RX_OK);
            }
            else
            {
                LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_CHKSUM);
            }

            LinIf_TRxIndication(channelIdx);
        }
        break;

    case LIN_BUS_SUB_STATE_TX_DATA:
        if(data == sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx])
        {
            sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx++;

            LinIf_TRxIndication(channelIdx);

            if(sLinDrv_ChannelInfo[channelIdx].frame.rxDataCntIdx >= sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen)
            {
                LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_FRAME_DATA, LIN_BUS_SUB_STATE_TX_CHECKSUM);

                /* send checksum */
                UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->checkSum);
            }
            else
            {
                uint8_t txRestCnt = 0, i = 0, txFreeCnt = 0;

                txRestCnt = sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->dataLen - sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx;
                txFreeCnt = 4u - UartDrv_GetTxCounter(sLinDrv_ChannelInfo[channelIdx].phyObj);
                if(txRestCnt > txFreeCnt)
                {
                    for(i = 0; i < txFreeCnt; i++)
                    {
                        /* send data */
                        UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                        sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                    }
                }
                else
                {
                    /* send data */
                    for(i = 0; i < txRestCnt; i++)
                    {
                        /* send data */
                        UartDrv_TxData(sLinDrv_ChannelInfo[channelIdx].phyObj, sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->frameData.poyload.byteData[sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx]);
                        sLinDrv_ChannelInfo[channelIdx].frame.txDataCntIdx++;
                    }
                }
            }
        }
        else
        {
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_TX_CHECK_ERR);
        }
        break;

    case LIN_BUS_SUB_STATE_TX_CHECKSUM:
        if(data == sLinDrv_ChannelInfo[channelIdx].frame.pduPtr->checkSum)
        {
            LinIf_TRxIndication(channelIdx);

            /* ready to header transmit or receive prepare */
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_TX_OK);
        }
        else
        {
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_CHKSUM);
        }
        break;

    default:
        break;
    }
}

/*! \brief The main funciont of state machine
 *
 * This function execute to process the various state of lin driver
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] data: the received data from lin hardware
 * \return: void
 */
void LinDrv_SmProc(uint8_t channelIdx, uint8_t data)
{
    if(linDrv_SmFuncTbl[sLinDrv_ChannelInfo[channelIdx].state.busMainState] != NULL)
    {
        linDrv_SmFuncTbl[sLinDrv_ChannelInfo[channelIdx].state.busMainState](channelIdx, data);
    }
}

/*! \brief Send the lin frame 
 *
 * This function execute to start the frame, the funcion is only used by master node
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] pduInfoPtr: the transmit pdu pointer
 * \return: bool
 */
bool LinDrv_SendFrame(uint8_t channelIdx, const Lin_PduType *pduInfoPtr)
{
    bool ret = true;

    /* ready to header transmit or receive prepare */
    LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_IDLE, LIN_BUS_SUB_STATE_IDLE);

    sLinDrv_ChannelInfo[channelIdx].frame.pduPtr = (Lin_PduType *)pduInfoPtr;

    UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
    UartDrv_SendLinBreakField(sLinDrv_ChannelInfo[channelIdx].phyObj);

    return ret;
}

/*! \brief The entry of ISR routine 
 *
 * This function execute to process the Isr routine
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] isrStatus: the ISR source to trigger the interrupt request
 * \return: void
 */
void LinDrv_TxRxInterruptHandler(uint8_t channelIdx, uint32_t isrStatus)
{
    if(((isrStatus & UARTDRV_STATUS_LBDT_DONE) != 0u) && (UartDrv_IsInterruptEnabled(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_SYNC_BREAK) == true))
    {
        LinDrv_SetState(channelIdx, LIN_BUS_MAIN_STATE_IDLE, LIN_BUS_SUB_STATE_IDLE);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
#if LINCFG_AUTO_SYNC_EN == 0u
        /* The break signal has been transmitted successfully */
        LinDrv_SmProc(channelIdx, LINDRV_BREAK_PATTERN);
#else
        /* The break signal has been transmitted successfully */
        LinDrv_SmProc(channelIdx, LINDRV_SYNC_PATTERN);
#endif
    }
    else
    {
#if LINCFG_AUTO_SYNC_EN == 0u
        if((isrStatus & UARTDRV_STATUS_LBDT_FAIL) != 0u)
        {
            UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
            LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_BREAK);
        }
#else
        if((isrStatus & UARTDRV_STATUS_ABRF) != 0u)
        {
            UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_LBDT_DONE);
        }
#endif
    }

    /* Tx break done */
    if(((isrStatus & UARTDRV_STATUS_SBRKD) != 0u) && (UartDrv_IsInterruptEnabled(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_SYNC_BREAK) == true))
    {
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_SBRKD);
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_FE | UARTDRV_STATUS_NF | UARTDRV_STATUS_ORE);
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_SYNC_BREAK, false);
    }
    else
    {
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_SBRKD);
    }

    /* Tx Empty */
    if(((isrStatus & UARTDRV_STATUS_TDRE) != 0u) && (UartDrv_IsInterruptEnabled(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_EMPTY) == true))
    {
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_TDRE);
        UartDrv_SetInterruptReq(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_EMPTY, false);
        LinDrv_SmProc(channelIdx, 0);
    }

    /* Tx Complete */
    if(((isrStatus & UARTDRV_STATUS_TC) != 0u) && (UartDrv_IsInterruptEnabled(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_TX_COMPLETE) == true))
    {
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_TC);
    }

    if(((isrStatus & UARTDRV_STATUS_FE) != 0u) || ((isrStatus & UARTDRV_STATUS_NF) != 0u) || ((isrStatus & UARTDRV_STATUS_ORE) != 0u))
    {
        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_FE | UARTDRV_STATUS_NF | UARTDRV_STATUS_ORE);
        LinDrv_SetOperationStatus(channelIdx, LIN_STATUS_ERR_FRAME);
    }
    else if(((isrStatus & UARTDRV_STATUS_RDRF) != 0u) && (UartDrv_IsInterruptEnabled(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_ISR_SRC_RX_FULL) == true))
    {
        /* Rx full */
        uint16_t rxData[4] = {0};
        uint8_t  rxNum = 0, i = 0;

        rxNum = UartDrv_GetRxCounter(sLinDrv_ChannelInfo[channelIdx].phyObj);
        for(i = 0; i < rxNum; i++)
        {
            rxData[i] = UartDrv_RxData(sLinDrv_ChannelInfo[channelIdx].phyObj);
        }

        UartDrv_ClearStatus(sLinDrv_ChannelInfo[channelIdx].phyObj, UARTDRV_STATUS_RDRF);

        for(i = 0; i < rxNum; i++)
        {
            LinDrv_SmProc(channelIdx, (rxData[i] & 0xFF));
        }
    }
}

/*! \brief The entry of ISR UART0
 *
 * This function execute to process interrupt handler
 *
 * \param[in] void: 
 * \return: void
 */
void UART0_RxTx_Handler(void)
{
#if LINCFG_CH0_USED == LINCFG_CH_ACTIVE
    uint32_t status = 0;

    status = sLinDrv_ChannelInfo[0].phyObj->reg->ISR;
    LinDrv_TxRxInterruptHandler(0, status);
#endif
}

/*! \brief The entry of ISR UART1
 *
 * This function execute to process interrupt handler
 *
 * \param[in] void: 
 * \return: void
 */
void UART1_RxTx_Handler(void)
{
#if LINCFG_CH1_USED == LINCFG_CH_ACTIVE
    uint32_t status = 0;
    status = sLinDrv_ChannelInfo[1].phyObj->reg->ISR;
    LinDrv_TxRxInterruptHandler(1, status);
#endif
}

/*! \brief The entry of ISR UART2
 *
 * This function execute to process interrupt handler
 *
 * \param[in] void: 
 * \return: void
 */
void UART2_RxTx_Handler(void)
{
#if LINCFG_CH2_USED == LINCFG_CH_ACTIVE 
    uint32_t status = 0;
    status = sLinDrv_ChannelInfo[2].phyObj->reg->ISR;
    LinDrv_TxRxInterruptHandler(2, status);
#endif
}

/*! \brief The entry of ISR UART3
 *
 * This function execute to process interrupt handler
 *
 * \param[in] void: 
 * \return: void
 */
void UART3_RxTx_Handler(void)
{
#if LINCFG_CH3_USED == LINCFG_CH_ACTIVE
    uint32_t status = 0;
    status = sLinDrv_ChannelInfo[3].phyObj->reg->ISR;
    LinDrv_TxRxInterruptHandler(3, status);
#endif
}
