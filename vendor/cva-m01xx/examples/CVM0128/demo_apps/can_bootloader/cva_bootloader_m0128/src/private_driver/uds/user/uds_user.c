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

#include "uds_user.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*! \brief The Data-by-ID definition of UDS
 */
typedef struct _Uds_DidBuffer_
{
    uint8_t buffer_F184[UDS_USER_DID_PRINT_FOOT_DATA_LEN]; /* print foot */
} Uds_DidBuffer;

/*******************************************************************************
 * the globals
 ******************************************************************************/

Uds_DidBuffer udsDidBuf;

/*******************************************************************************
 * the constants
 ******************************************************************************/

static const Uds_ServiceType udsServiceTable[UDS_SERVICE_NUM] = {
  /* sid   minLen   subFuncOwner    default         extend          program */
  /*                                func    phy     func   phy      func   phy                          */
    {0x10, 2, true,  {true, true},   {true, true},   {true, true},   UdsService10_SessionControl       },
    {0x11, 2, true,  {true, true},   {true, true},   {true, true},   UdsService11_ResetEcu             },
    {0x27, 2, true,  {false, false}, {false, true},  {false, true},  UdsService27_SecurityAccess       },
    {0x28, 3, true,  {false, false}, {true, true},   {false, false}, UdsService28_CommunicationControl },
    {0x3E, 2, true,  {true, true},   {true, true},   {true, true},   UdsService3E_TesterPresent        },
    {0x85, 2, true,  {false, false}, {true, true},   {false, false}, UdsService85_ControlDtcSetting    },
    {0x22, 3, false, {false, true},  {false, true},  {false, true},  UdsService22_ReadDataByIdentifier },
    {0x2E, 4, false, {false, false}, {false, true},  {false, true},  UdsService2E_WriteDataByIdentifier},
    {0x31, 4, true,  {false, false}, {false, true},  {false, true},  UdsService31_RoutineControl       },
    {0x34, 5, false, {false, false}, {false, false}, {false, true},  UdsService34_RequestDownload      },
    {0x36, 2, false, {false, false}, {false, false}, {false, true},  UdsService36_TransferData         },
    {0x37, 1, false, {false, false}, {false, false}, {false, true},  UdsService37_RequestTransferExit  },
};

static const bool udsSecurityTable[UDS_SERVICE_NUM][UDS_SA_LEVEL_NUM] = {
    {false, false, false}, /* 0x10 */
    {false, false, false}, /* 0x11 */
    {false, false, false}, /* 0x27 */
    {false, false, false}, /* 0x28 */
    {false, false, false}, /* 0x3E */
    {false, false, false}, /* 0x85 */
    {false, false, false}, /* 0x22 */
    {false, false, false}, /* 0x2E */
    {false, false, false}, /* 0x31 */
    {false, false, false}, /* 0x34 */
    {false, false, false}, /* 0x36 */
    {false, false, false}, /* 0x37 */
};

Uds_DidType udsDidTable[] = {
    {UDS_USER_DID_PRINT_FOOT, UDS_DID_TYPE_RAM_RW, UDS_SESSION_PROGRAMMING, UDS_SA_LEVEL_9, udsDidBuf.buffer_F184, BYTES_OF(udsDidBuf.buffer_F184)},
};

/*******************************************************************************
 * the functions
 ******************************************************************************/

void Uds_UserInit(UdsType *obj, const Uds_ParamsType *pParams)
{
    Uds_Init(obj, pParams);

    obj->seviceTable   = udsServiceTable;
    obj->securityTable = &udsSecurityTable[0][0];
    obj->serviceNum    = UDS_SERVICE_NUM;
    obj->didTable      = udsDidTable;
    obj->didNum        = sizeof(udsDidTable) / sizeof(Uds_DidType);
}
