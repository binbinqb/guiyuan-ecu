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
#include "lin_cfg.h"
#include "lin_schedule_cfg.h"
#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
#include "lin_schedule_cfg_master.h"
#endif
#include "lin_schedule_cfg_slave.h"


/*******************************************************************************
 * the defines
 ******************************************************************************/

#if 0 /* Fixed PID Value list */
#endif

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

Lin_FrameDataType        linScheduleCfg_FrameData[LINSCHCFG_PID_IDX_NUM];
Lin_FrameAccessStateType linScheduleCfg_FrameAccessState[LINSCHCFG_PID_IDX_NUM];

/* The total frames in the LIN-BUS */
const Lin_FrameGeneralityType linScheduleCfg_BusFrameInfoTbl[LINSCHCFG_PID_IDX_NUM] = {
  /* These space are for unconditoinal frame, each event-trigger should be associate with one unconditional frame */
    {.pid = 0xC1, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[0],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[0] },
    {.pid = 0x42, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[1],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[1] },
    {.pid = 0x03, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[2],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[2] },
    {.pid = 0xC4, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[3],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[3] },
    {.pid = 0x85, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[4],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[4] },
    {.pid = 0x06, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[5],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[5] },
    {.pid = 0x47, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[6],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[6] },
    {.pid = 0x08, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[7],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[7] },
    {.pid = 0x49, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[8],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[8] },
    {.pid = 0xCA, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[9],  .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[9] },
    {.pid = 0x8B, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[10], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[10]},
    {.pid = 0x4C, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[11], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[11]},
    {.pid = 0x0D, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[12], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[12]},
    {.pid = 0x8E, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[13], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[13]},
    {.pid = 0xCF, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[14], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[14]},
    {.pid = 0x50, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[15], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[15]},
    {.pid = 0x11, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[16], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[16]},
    {.pid = 0x92, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[17], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[17]},
    {.pid = 0xD3, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[18], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[18]},
    {.pid = 0x14, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[19], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[19]},
    {.pid = 0x55, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[20], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[20]},
    {.pid = 0xD6, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[21], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[21]},
    {.pid = 0x97, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[22], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[22]},
    {.pid = 0xD8, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[23], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[23]},
    {.pid = 0x99, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[24], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[24]},
    {.pid = 0x1A, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[25], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[25]},
    {.pid = 0x5B, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[26], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[26]},
    {.pid = 0x9C, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[27], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[27]},
    {.pid = 0xDD, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[28], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[28]},
    {.pid = 0x5E, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[29], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[29]},
    {.pid = 0x1F, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[30], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[30]},
    {.pid = 0x20, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[31], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[31]},

 /* Notice: the master node cannot be published of an event-triggered frame! These space are for event frame */
    {.pid = 0x61, .frameLen = 0, .pFrameDataPtr = &linScheduleCfg_FrameData[32], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[32]},
    {.pid = 0xE2, .frameLen = 0, .pFrameDataPtr = &linScheduleCfg_FrameData[33], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[33]},

 /* The last two are for diag frame */
    {.pid = 0x3C, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[34], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[34]},
    {.pid = 0x7D, .frameLen = 8, .pFrameDataPtr = &linScheduleCfg_FrameData[35], .pFrameAccessStatePtr = &linScheduleCfg_FrameAccessState[35]}
};

const LinSchedule_TblInfoType LinScheduleCfg_TblInfo = {
/* Public generality parameters for master node and slave node */
    .frameGeneralityNum = GET_GENERALITY_SIZE(linScheduleCfg_BusFrameInfoTbl),
    .pFrameGenerality   = &linScheduleCfg_BusFrameInfoTbl[0],

/* If node is used as master */
#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
    .chxTableInfo[0] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Master_FrameAttribute),
        .pChxFrameAttribute   = &linScheduleCfg_Master_FrameAttribute[0],
        .chxScheduleTblNum    = GET_SCHEDULETBL_SIZE(LinSchedule_Master_ScheduleTblList),
        .pChxScheduleTblList  = &LinSchedule_Master_ScheduleTblList[0]},

 /* One more channel are used by master, but only one channel is used as master node, the rest channels are as slave node */
#if LINCFG_CH_NUM > 1u
    .chxTableInfo[1] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave0_FrameAttribute), 
        .pChxFrameAttribute = &linScheduleCfg_Slave0_FrameAttribute[0], 
        .chxScheduleTblNum = GET_SCHEDULETBL_SIZE(LinSchedule_Slave0_ScheduleTblList), 
        .pChxScheduleTblList = &LinSchedule_Slave0_ScheduleTblList[0]},
#endif

#if LINCFG_CH_NUM > 2u
    .chxTableInfo[2] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave1_FrameAttribute), 
        .pChxFrameAttribute = &linScheduleCfg_Slave1_FrameAttribute[0], 
        .chxScheduleTblNum = GET_SCHEDULETBL_SIZE(LinSchedule_Slave1_ScheduleTblList), 
        .pChxScheduleTblList = &LinSchedule_Slave1_ScheduleTblList[0]},
#endif

#if LINCFG_CH_NUM > 3u
    .chxTableInfo[3] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave2_FrameAttribute), 
        .pChxFrameAttribute = &linScheduleCfg_Slave2_FrameAttribute[0], 
        .chxScheduleTblNum = GET_SCHEDULETBL_SIZE(LinSchedule_Slave2_ScheduleTblList), 
        .pChxScheduleTblList = &LinSchedule_Slave2_ScheduleTblList[0]}
#endif
#else
/* If node is used as slave */
#if LINCFG_CH_NUM > 0u
    .chxTableInfo[0] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave0_FrameAttribute),
        .pChxFrameAttribute   = &linScheduleCfg_Slave0_FrameAttribute[0],
        .chxScheduleTblNum    = GET_SCHEDULETBL_SIZE(LinSchedule_Slave0_ScheduleTblList),
        .pChxScheduleTblList  = &LinSchedule_Slave0_ScheduleTblList[0]},
#endif
#if LINCFG_CH_NUM > 1u
    .chxTableInfo[1] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave0_FrameAttribute),
        .pChxFrameAttribute   = &linScheduleCfg_Slave0_FrameAttribute[0],
        .chxScheduleTblNum    = GET_SCHEDULETBL_SIZE(LinSchedule_Slave0_ScheduleTblList),
        .pChxScheduleTblList  = &LinSchedule_Slave0_ScheduleTblList[0]},
#endif

#if LINCFG_CH_NUM > 2u
    .chxTableInfo[2] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave1_FrameAttribute), 
        .pChxFrameAttribute = &linScheduleCfg_Slave1_FrameAttribute[0], 
        .chxScheduleTblNum = GET_SCHEDULETBL_SIZE(LinSchedule_Slave1_ScheduleTblList), 
        .pChxScheduleTblList = &LinSchedule_Slave1_ScheduleTblList[0]},
#endif

#if LINCFG_CH_NUM > 3u
    .chxTableInfo[3] = {
        .chxFrameAttributeNum = GET_ATTRIBUTE_SIZE(linScheduleCfg_Slave2_FrameAttribute), 
        .pChxFrameAttribute = &linScheduleCfg_Slave2_FrameAttribute[0], 
        .chxScheduleTblNum = GET_SCHEDULETBL_SIZE(LinSchedule_Slave2_ScheduleTblList), 
        .pChxScheduleTblList = &LinSchedule_Slave2_ScheduleTblList[0]}
#endif
#endif

};

/*******************************************************************************
 * the functions
 ******************************************************************************/
