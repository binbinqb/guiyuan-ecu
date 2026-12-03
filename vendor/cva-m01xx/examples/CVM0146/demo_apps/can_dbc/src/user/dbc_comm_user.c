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

#include "dbc_comm_user.h"
#include "dbc_generated.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the forward declarations
 ******************************************************************************/

static inline void DbcComm_packTxMsg_Msg2(struct _DbcCommType_ *obj, DbcComm_CanMsgType* pMsg);
static inline void DbcComm_packTxMsg_Msg3(struct _DbcCommType_ *obj, DbcComm_CanMsgType* pMsg);

static inline void DbcComm_unpackRxMsg_Msg1(struct _DbcCommType_ *obj, const DbcComm_CanMsgType* pMsg);

/*******************************************************************************
 * the constants
 ******************************************************************************/

const DbcComm_RxMsgInfoType c_ctrlCommRxMsgInfoTable[DBC_COMM_RxMsg_Num] = {
    {DBCCOMM_NODE_0, DBC_GENERATED_MESSAGE1_FRAME_ID, 10, DbcComm_unpackRxMsg_Msg1},
};

const DbcComm_TxMsgInfoType c_ctrlCommTxMsgInfoTable[DBC_COMM_TxMsg_Num] = {
    {DBCCOMM_NODE_0, DBC_GENERATED_MESSAGE2_FRAME_ID, 10, DbcComm_packTxMsg_Msg2},
    {DBCCOMM_NODE_0, DBC_GENERATED_MESSAGE3_FRAME_ID, 10, DbcComm_packTxMsg_Msg3},
};

/*******************************************************************************
 * the globals
 ******************************************************************************/

DbcComm_TxMsgType   dbcCommTxMsg[DBC_COMM_TxMsg_Num];
DbcComm_RxMsgType   dbcCommRxMsg[DBC_COMM_RxMsg_Num];
DbcComm_InputsType  dbcCommInputs;
DbcComm_OutputsType dbcCommOutputs;

/*******************************************************************************
 * the functions
 ******************************************************************************/

void DbcCommUser_Init(DbcCommType *obj, const DbcComm_ParamsType* pParams)
{
    obj->rxMsgArray = dbcCommRxMsg;
    obj->txMsgArray = dbcCommTxMsg;
    obj->rxMsgNum   = DBC_COMM_RxMsg_Num;
    obj->txMsgNum   = DBC_COMM_TxMsg_Num;
    obj->pInputs    = &dbcCommInputs;
    obj->pOutputs   = &dbcCommOutputs;

    uint16_t i = 0;
    /* Process send message */
    for(i = 0; i < obj->txMsgNum; ++i)
    {
        obj->txMsgArray[i].pInfo = &c_ctrlCommTxMsgInfoTable[i];
    }

    /* Process received message */
    for(i = 0; i < obj->rxMsgNum; ++i)
    {
        obj->rxMsgArray[i].pInfo = &c_ctrlCommRxMsgInfoTable[i];
    }

    /* super initialize */
    DbcComm_Init(obj, pParams);
}

void DbcComm_packTxMsg_Msg2(struct _DbcCommType_ *obj, DbcComm_CanMsgType* pMsg)
{
    struct dbc_generated_message2_t frame;
    frame.speed         = dbc_generated_message2_speed_encode(obj->pOutputs->speed_rpm);
    frame.actual_torque = dbc_generated_message2_actual_torque_encode(obj->pOutputs->actualTorque_Nm);
    dbc_generated_message2_pack(pMsg->data, &frame, 8);
    pMsg->id = obj->txMsgArray[DBC_COMM_TxMsg_Msg2].pInfo->id;
}

void DbcComm_packTxMsg_Msg3(struct _DbcCommType_ *obj, DbcComm_CanMsgType* pMsg)
{
    struct dbc_generated_message3_t frame;
    frame.temperature     = dbc_generated_message3_temperature_encode(obj->pOutputs->temperature_degK);
    frame.average_voltage = dbc_generated_message3_average_voltage_encode(obj->pOutputs->averageVoltage_V);
    dbc_generated_message3_pack(pMsg->data, &frame, 8);
    pMsg->id = obj->txMsgArray[DBC_COMM_TxMsg_Msg3].pInfo->id;
}

void DbcComm_unpackRxMsg_Msg1(struct _DbcCommType_ *obj, const DbcComm_CanMsgType* pMsg)
{
    /* polyspace DEFECT:NON_INIT_VAR [No action planned:Low] "No need to initialize this struct" */
    struct dbc_generated_message1_t frame;
    if(0 == dbc_generated_message1_unpack(&frame, pMsg->data, pMsg->length)) {
        obj->pInputs->enable           = dbc_generated_message1_enable_decode(frame.enable);
        obj->pInputs->torqueCommand_Nm = dbc_generated_message1_torque_command_decode(frame.torque_command);
    }
}
