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

#include <string.h>
#include <stddef.h>
#include "at24cxx.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/

void At24cxx_Init(At24cxx_Type *at24cxx,
                  uint8_t (*pI2c_ReadBytes)(uint8_t *, uint16_t),
                  uint8_t (*pI2c_WriteBytes)(uint8_t *, uint16_t))
{
    if(pI2c_ReadBytes)
    {
        at24cxx->pI2c_ReadBytes = pI2c_ReadBytes;
    }
    if(pI2c_WriteBytes)
    {
        at24cxx->pI2c_WriteBytes = pI2c_WriteBytes;
    }
}

At24cxx_TransferRst At24cxx_ReadBytes(At24cxx_Type *at24cxx,
                                      uint8_t      *pBuffer,
                                      uint16_t      readAddr,
                                      uint16_t      numToRead)
{
    if(0 == numToRead)
    {
        return At24cxx_TransferFail;
    }
    if(NULL == at24cxx->pI2c_WriteBytes || NULL == at24cxx->pI2c_ReadBytes)
    {
        return At24cxx_TransferFail;
    }
    at24cxx->writeBuf[0] = readAddr >> 8;
    at24cxx->writeBuf[1] = readAddr % 256;
    if(at24cxx->pI2c_WriteBytes(at24cxx->writeBuf, 2))
    {
        return At24cxx_TransferFail;
    }
    if(at24cxx->pI2c_ReadBytes(pBuffer, numToRead))
    {
        return At24cxx_TransferFail;
    }
    return At24cxx_TransferSuccess;
}

At24cxx_TransferRst At24cxx_WriteBytes(At24cxx_Type *at24cxx,
                                       uint8_t      *pBuffer,
                                       uint16_t      writeAddr,
                                       uint16_t      numToWrite)
{
    if(0 == numToWrite || numToWrite > (AT24CXX_WRITE_BUF_SIZE - 2))
    {
        return At24cxx_TransferFail;
    }
    if(NULL == at24cxx->pI2c_WriteBytes)
    {
        return At24cxx_TransferFail;
    }
    at24cxx->writeBuf[0] = writeAddr >> 8;
    at24cxx->writeBuf[1] = writeAddr % 256;
    memcpy(at24cxx->writeBuf + 2, pBuffer, numToWrite);
    if(at24cxx->pI2c_WriteBytes(at24cxx->writeBuf, numToWrite + 2) == 0)
    {
        return At24cxx_TransferSuccess;
    }
    else
    {
        return At24cxx_TransferFail;
    }
}
