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

#ifndef _DBC_COMM_USER_H_
#define _DBC_COMM_USER_H_

/*! \brief Contains public interface to various functions related
 *         to the CAN communication using the CAN dbc file.
 *         This module is the adapter for the generated c code from dbc file.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include "dbc_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*! \brief Defines the enumeration of DBC_COMM RX message
 */
typedef enum
{
    DBC_COMM_RxMsg_Msg1 = 0,

    DBC_COMM_RxMsg_Num,
} DBC_COMM_RxMsg_e;

/*! \brief Defines the enumeration of DBC_COMM TX message
 */
typedef enum
{
    DBC_COMM_TxMsg_Msg2 = 0,
    DBC_COMM_TxMsg_Msg3,

    DBC_COMM_TxMsg_Num,
} DBC_COMM_TxMsg_e;

/*! \brief Concrete definition of all the inputs for DBC_COMM object
 * \details The inputs of DBC_COMM are for the RX message to parse
 */
struct _DbcComm_InputsType_
{
    bool  enable;
    float torqueCommand_Nm;
};

/*! \brief Concrete definition of all the outputs for DBC_COMM object
 * \details The outputs of DBC_COMM are for the TX message to send out
 */
struct _DbcComm_OutputsType_
{
    float speed_rpm;
    float actualTorque_Nm;
    float temperature_degK;
    float averageVoltage_V;
};

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initialize the DbcComm object
 *
 * This function initialize the
 *
 * \param[in] obj : pointer to DbcComm instance
 * \param[in] pParams : parameters used for initialization
 */
extern void DbcCommUser_Init(DbcCommType *obj, const DbcComm_ParamsType* pParams);

#ifdef __cplusplus
}
#endif /* extern "C" */

#endif /* _DBC_COMM_USER_H_ */
