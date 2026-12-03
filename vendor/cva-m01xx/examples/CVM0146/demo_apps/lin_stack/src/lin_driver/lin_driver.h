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

#ifndef _LIN_DRIVER_H_
#define _LIN_DRIVER_H_

/*! \brief his file exports Lin driver
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include "../lin_type.h"
#include "mcu.h"

/*! \addtogroup lin_driver
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*Response timeout = ((10 * (Datalength + 1) * 1.4)
               = ((Datalength +1) * (14))*/
#define LINDRV_TOLERANCE_VALUE (14UL)

#define LINDRV_PDU_FIFO_NUM    (5u)

#define LINDRV_PHY_FIFO_DEPTH  (4u)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum
{
    LIN_BUS_MAIN_STATE_IDLE = 0u,
    LIN_BUS_MAIN_STATE_FRAME_HEADER,
    LIN_BUS_MAIN_STATE_FRAME_DATA,

    LIN_BUS_MAIN_STATE_NUM
} LinDrv_BusMainStateType;

typedef enum
{
    LIN_BUS_SUB_STATE_IDLE = 0u,
    LIN_BUS_SUB_STATE_TX_RX_BREAK,
    LIN_BUS_SUB_STATE_TX_RX_SYNC,
    LIN_BUS_SUB_STATE_TX_RX_PID,
    LIN_BUS_SUB_STATE_TX_DATA,
    LIN_BUS_SUB_STATE_TX_END,
    LIN_BUS_SUB_STATE_TX_CHECKSUM,
    LIN_BUS_SUB_STATE_RX_DATA,
    LIN_BUS_SUB_STATE_RX_CHECKSUM,
    LIN_BUS_SUB_STATE_RX_END

} LinDrv_BusSubStateType;

typedef struct
{
    LinDrv_BusMainStateType busMainState;
    LinDrv_BusSubStateType  busSubState;
} LinDrv_StateType;

typedef struct
{
    Lin_PduType requestPdu[LINDRV_PDU_FIFO_NUM];
    uint8_t     reqWriteInIdx;
    uint8_t     reqReadOutIdx;
    uint8_t     reqByteIdx;

    Lin_PduType responsePdu[LINDRV_PDU_FIFO_NUM];
    uint8_t     respWriteInIdx;
    uint8_t     respReadOutIdx;
    uint8_t     respByteIdx;

    Lin_PduType pdu[LINDRV_PDU_FIFO_NUM];
    uint8_t     writeInIdx;
    uint8_t     readOutIdx;
    uint8_t     byteIdx;
    uint8_t     pduIdx;

} LinDrv_PduType;

typedef struct
{
    Lin_PduType *pduPtr;
    uint16_t     rxDataCntIdx;
    uint16_t     txDataCntIdx;
} LinDrv_FrameInfoType;

typedef struct
{
    uint8_t              instanceIdx;
    UartDrvType         *phyObj;
    Lin_NodeType         nodeType;
    LinDrv_StateType     state;
    LinDrv_FrameInfoType frame;
    bool                 initialed;

} LinDrv_ChannelInfoType;

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/
/*! \brief Lin module initialize
 *
 * This function execute to initialize the lin module
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] nodeType: select the node is used as slave or master
 * \return: void
 */
extern void LinDrv_Init(uint8_t channelIdx, Lin_NodeType nodeType);

/*! \brief De-initialize the lin module
 *
 * This function execute to configurate the lin module,
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: void
 */
extern void    LinDrv_DeInit(uint8_t channelIdx);

/*! \brief Reset the lin module
 *
 * This function execute to reset the lin module, be called when lin transfer is timeout
 *
 * \param[in] channelIdx:  which physical channel of lin to be selected
 * \return: void
 */
extern void    LinDrv_Reset(uint8_t channelIdx);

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
extern uint8_t LinDrv_CalculateChecksum(Lin_CheckSumType checkSumType, uint8_t pid, const uint8_t *sduPtr, uint8_t dataLen);

/*! \brief Send the lin frame
 *
 * This function execute to start the frame, the funcion is only used by master node
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \param[in] pduInfoPtr: the transmit pdu pointer
 * \return: bool
 */
extern bool    LinDrv_SendFrame(uint8_t channelIdx, const Lin_PduType *pduInfoPtr);

/*! \brief Send the signla of wakeup
 *
 * This function execute the transmition of wake-up signal
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: void
 */
extern void    LinDrv_SendWakeUpSignal(uint8_t channelIdx);

/*! \brief Get the signal of wake-up
 *
 * This function execute to get the signal of wake-up
 *
 * \param[in] channelIdx: which physical channel of lin to be selected
 * \return: true: wake-up signal is valid
 *          false: wake-up signal is invalid
 */
extern bool    LinDrv_GetWakeupSignal(uint8_t channelIdx);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _LIN_DRIVER_H_ */
