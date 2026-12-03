#include "lin.h"
#include <string.h>

uint8_t Lin_u8CalculateChecksum(LinStack_CheckSumType CheckSumType, const Lin_DataBufferType *pData, uint8_t DataBytesLen)
{
    uint16_t tCheckSum = 0;
    uint8_t i = 0;

    if ((pData->frame.pid == LIN_3C_PID) || (pData->frame.pid == LIN_3D_PID))
    {
        tCheckSum = 0;
    }
    else
    {
        if (CheckSumType == LINSTACK_CHECKSUM_ENHANCED)
        {
            tCheckSum = pData->frame.pid;
        }
    }

    for (i = 0; i < DataBytesLen; i++)
    {
        tCheckSum += pData->frame.data[i];
        tCheckSum = tCheckSum > 0xFF ? ((tCheckSum + 1) & 0x00FF) : tCheckSum;
    }

    return tCheckSum = (uint8_t)(~tCheckSum);
}


void Lin_MovUdsDataToSend(Uds_LinFrameBufferInfoType *UdsDataRingBuffer, Lin_FrameTransInfoType *LinSingleFrame)
{
    if (UdsDataRingBuffer->TxWrIdx == 0)
    {
        UdsDataRingBuffer->TxRdIdx = FRAME_BUFFER_FIFO_SIZE - 1;
    }
    else
    {
        UdsDataRingBuffer->TxRdIdx = UdsDataRingBuffer->TxWrIdx - 1;
    }
    memcpy(LinSingleFrame->txData.frame.data, UdsDataRingBuffer->UdsTxMsg[UdsDataRingBuffer->TxRdIdx].data, 8);
}

void Lin_SFrameInsertToBuf(Uds_LinFrameBufferInfoType *LinDataRingBuffer, Lin_FrameTransInfoType *LinSingleFrame)
{

    int len_index;
    LinDataRingBuffer->UdsRxMsg[LinDataRingBuffer->wrIdx].msgId = LinSingleFrame->rxData.frame.pid; /* to be transfered to ID if needed */

 
    for (len_index = 0; len_index < LIN_DATA_BUFFER_SIZE; len_index++)
    {
        LinDataRingBuffer->UdsRxMsg[LinDataRingBuffer->wrIdx].data[len_index] = LinSingleFrame->rxData.frame.data[len_index];
    }

    /* memcpy(LinDataRingBuffer->UdsRxMsg[LinDataRingBuffer->wrIdx].data, LinSingleFrame->rxData.data, LIN_DATA_BUFFER_SIZE); */

    LinDataRingBuffer->UdsRxMsg[LinDataRingBuffer->wrIdx].dlc = len_index;

    LinDataRingBuffer->wrIdx++;

    if (LinDataRingBuffer->wrIdx >= FRAME_BUFFER_FIFO_SIZE)
    {
        LinDataRingBuffer->wrIdx = 0;
    }
}
