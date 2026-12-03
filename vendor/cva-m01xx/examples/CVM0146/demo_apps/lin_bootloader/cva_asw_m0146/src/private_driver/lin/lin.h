
#ifndef _LIN_H_
#define _LIN_H_

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include "drivers/uart/uart_drv.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define LIN_DATA_BUFFER_SIZE (8u)
#define LIN_FRAME_SIZE (LIN_DATA_BUFFER_SIZE + 3u)
#define FRAME_BUFFER_FIFO_SIZE (32u)
#define LIN_SYNC_HEADER (0x55)

#define LIN_3D_PID (0x7D)
#define LIN_3C_PID (0x3c)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef enum
{
    LINSTACK_CHECKSUM_NONE = 0u,
    LINSTACK_CHECKSUM_CLASSIC = LINSTACK_CHECKSUM_NONE,
    LINSTACK_CHECKSUM_ENHANCED,

    LINSTACK_CHECKSUM_NUM
} LinStack_CheckSumType;

typedef enum
{
    LIN_STATE_IDLE = 0u,
    LIN_STATE_BREAK,
    LIN_STATE_SYNC_HEDADER,
    LIN_STATE_PID,
    LIN_STATE_DATA,
    LIN_STATE_CHECKSUM
} Lin_StateType;
typedef union
{
    uint8_t value[LIN_FRAME_SIZE];
    struct
    {
        uint8_t syncHeader;
        uint8_t pid;
        uint8_t data[LIN_DATA_BUFFER_SIZE];
        uint8_t checkSum;
    } frame;
} Lin_DataBufferType;

typedef struct
{
    Lin_StateType state;
    UartDrvType uartDrv;
    bool txIsrReq;
    uint8_t txCnt;  /* the current transmitted data index in tx buffer */
    uint8_t txNums; /* the total bytes numbers to be transmit */
    uint8_t rxCnt;  /* the current received data to filled in rx buffer */
    uint8_t rxNums; /* the total received numbers */
    Lin_DataBufferType txData;
    Lin_DataBufferType rxData;
} Lin_FrameTransInfoType;

typedef struct _LinFrame_MsgObjType_
{
    uint8_t msgBufId; /*!< Unique ID for message where it located in message buffer */
    uint32_t msgId;   /*!< 11-bit or 29-bit message ID */
    uint8_t data[8];  /*!< Message data field. Maximum 64 bytes, the valid length was
                            determined by message DLC */
    uint8_t dlc;      /*!< Message DLC get from the latest received message */
} LinFrame_MsgObjType;

typedef struct
{
    LinFrame_MsgObjType UdsRxMsg[FRAME_BUFFER_FIFO_SIZE];
    LinFrame_MsgObjType UdsTxMsg[FRAME_BUFFER_FIFO_SIZE];
    uint8_t wrIdx;
    uint8_t rdIdx;
    uint8_t TxWrIdx;
    uint8_t TxRdIdx;
    bool UdsTxWrDone;
} Uds_LinFrameBufferInfoType;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/
uint8_t Lin_u8CalculateChecksum(LinStack_CheckSumType CheckSumType, const Lin_DataBufferType *pData, uint8_t DataBytesLen);
void Lin_MovUdsDataToSend(Uds_LinFrameBufferInfoType* UdsDataRingBuffer, Lin_FrameTransInfoType *LinSingleFrame);
void Lin_SFrameInsertToBuf(Uds_LinFrameBufferInfoType* LinDataRingBuffer, Lin_FrameTransInfoType* LinSingleFrame);

#endif
