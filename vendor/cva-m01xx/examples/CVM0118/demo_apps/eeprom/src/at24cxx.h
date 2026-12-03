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

#ifndef _AT24CXX_H_
#define _AT24CXX_H_

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define AT24CXX_WRITE_BUF_SIZE (64 + 2)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

typedef struct
{
    uint8_t (*pI2c_ReadBytes)(uint8_t *, uint16_t);
    uint8_t (*pI2c_WriteBytes)(uint8_t *, uint16_t);
    uint8_t writeBuf[AT24CXX_WRITE_BUF_SIZE];
} At24cxx_Type;

typedef enum
{
    At24cxx_TransferSuccess = 0U,
    At24cxx_TransferFail,
} At24cxx_TransferRst;

/*******************************************************************************
 * the globals
 ******************************************************************************/

// extern At24cxx_I2cType at24cxx_I2cDrv;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

void At24cxx_Init(At24cxx_Type *at24cxx,
                  uint8_t (*pI2c_ReadBytes)(uint8_t *, uint16_t),
                  uint8_t (*pI2c_WriteBytes)(uint8_t *, uint16_t));

At24cxx_TransferRst At24cxx_ReadBytes(At24cxx_Type *at24cxx,
                                      uint8_t      *pBuffer,
                                      uint16_t      readAddr,
                                      uint16_t      numToRead);

At24cxx_TransferRst At24cxx_WriteBytes(At24cxx_Type *at24cxx,
                                       uint8_t      *pBuffer,
                                       uint16_t      writeAddr,
                                       uint16_t      numToWrite);

#ifdef __cplusplus
}
#endif /* extern "C" */

#endif /* _AT24CXX_H_ */
