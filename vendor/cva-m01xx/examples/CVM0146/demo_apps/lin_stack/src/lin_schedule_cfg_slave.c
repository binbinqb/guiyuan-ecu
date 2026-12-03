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

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

#if LINCFG_CH_NUM > 0u

const LinSchedule_FrameAttributeType linScheduleCfg_Slave0_FrameAttribute[LINSCHCFG_PID_IDX_NUM] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },

 /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},

 /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_PUBLISH   }
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave0_NormalTbl[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_1},
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   }
};

/* Event - Trigger Frame */
/* Notice: the master node cannot be published of an event-triggered frame! */
/* Notice: event-triggered frames and their associated frames should not appear in the same schedule table! */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave0_CollisionTbl_0[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave0_CollisionTbl_1[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave0_DiagTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblListType LinSchedule_Slave0_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM] = {
    [LINSCHCFG_TBL_IDX_NULL]        = {.tblIdx = LINSCHCFG_TBL_IDX_NULL,        .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_0]    = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_0,    .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = &linScheduleCfg_Slave0_NormalTbl[0],      .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave0_NormalTbl)     },
    [LINSCHCFG_TBL_IDX_COLLISION_0] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_0, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave0_CollisionTbl_0[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave0_CollisionTbl_0)},
    [LINSCHCFG_TBL_IDX_COLLISION_1] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_1, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave0_CollisionTbl_1[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave0_CollisionTbl_1)},
    [LINSCHCFG_TBL_IDX_DIAG]        = {.tblIdx = LINSCHCFG_TBL_IDX_DIAG,        .tblType = LINSCH_TBL_TYPE_DIAG,        .pScheduleTblInfo = &linScheduleCfg_Slave0_DiagTbl[0],        .frameNum = 2                                                               },
    [LINSCHCFG_TBL_IDX_SLEEP]       = {.tblIdx = LINSCHCFG_TBL_IDX_SLEEP,       .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
};

#endif

#if LINCFG_CH_NUM > 1u
const LinSchedule_FrameAttributeType linScheduleCfg_Slave1_FrameAttribute[LINSCHCFG_PID_IDX_NUM] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },

 /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},

 /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_PUBLISH   }
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave1_NormalTbl[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_1},
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   }
};

/* Event - Trigger Frame */
/* Notice: the master node cannot be published of an event-triggered frame! */
/* Notice: event-triggered frames and their associated frames should not appear in the same schedule table! */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave1_CollisionTbl_0[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave1_CollisionTbl_1[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave1_DiagTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblListType LinSchedule_Slave1_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM] = {
    [LINSCHCFG_TBL_IDX_NULL]        = {.tblIdx = LINSCHCFG_TBL_IDX_NULL,        .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_0]    = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_0,    .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = &linScheduleCfg_Slave1_NormalTbl[0],      .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave1_NormalTbl)     },
    [LINSCHCFG_TBL_IDX_COLLISION_0] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_0, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave1_CollisionTbl_0[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave1_CollisionTbl_0)},
    [LINSCHCFG_TBL_IDX_COLLISION_1] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_1, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave1_CollisionTbl_1[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave1_CollisionTbl_1)},
    [LINSCHCFG_TBL_IDX_DIAG]        = {.tblIdx = LINSCHCFG_TBL_IDX_DIAG,        .tblType = LINSCH_TBL_TYPE_DIAG,        .pScheduleTblInfo = &linScheduleCfg_Slave1_DiagTbl[0],        .frameNum = 2                                                               },
    [LINSCHCFG_TBL_IDX_SLEEP]       = {.tblIdx = LINSCHCFG_TBL_IDX_SLEEP,       .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
};

#endif

#if LINCFG_CH_NUM > 2u

const LinSchedule_FrameAttributeType linScheduleCfg_Slave2_FrameAttribute[LINSCHCFG_PID_IDX_NUM] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },

 /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},

 /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_PUBLISH   }
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave2_NormalTbl[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_1},
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   }
};

/* Event - Trigger Frame */
/* Notice: the master node cannot be published of an event-triggered frame! */
/* Notice: event-triggered frames and their associated frames should not appear in the same schedule table! */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave2_CollisionTbl_0[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave2_CollisionTbl_1[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave2_DiagTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblListType LinSchedule_Slave2_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM] = {
    [LINSCHCFG_TBL_IDX_NULL]        = {.tblIdx = LINSCHCFG_TBL_IDX_NULL,        .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_0]    = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_0,    .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = &linScheduleCfg_Slave2_NormalTbl[0],      .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave2_NormalTbl)     },
    [LINSCHCFG_TBL_IDX_COLLISION_0] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_0, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave2_CollisionTbl_0[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave2_CollisionTbl_0)},
    [LINSCHCFG_TBL_IDX_COLLISION_1] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_1, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave2_CollisionTbl_1[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave2_CollisionTbl_1)},
    [LINSCHCFG_TBL_IDX_DIAG]        = {.tblIdx = LINSCHCFG_TBL_IDX_DIAG,        .tblType = LINSCH_TBL_TYPE_DIAG,        .pScheduleTblInfo = &linScheduleCfg_Slave2_DiagTbl[0],        .frameNum = 2                                                               },
    [LINSCHCFG_TBL_IDX_SLEEP]       = {.tblIdx = LINSCHCFG_TBL_IDX_SLEEP,       .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
};

#endif

/* Notice: if node is used as slave node, then the max slave node nums is equal to the actual physical channel number */
#if LINCFG_NODE_USED == LINCFG_NODE_SLAVE
#if LINCFG_CH_NUM > 3u

const LinSchedule_FrameAttributeType linScheduleCfg_Slave3_FrameAttribute[LINSCHCFG_PID_IDX_NUM] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },

 /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},

 /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_PUBLISH   }
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave3_NormalTbl[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_1},
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   }
};

/* Event - Trigger Frame */
/* Notice: the master node cannot be published of an event-triggered frame! */
/* Notice: event-triggered frames and their associated frames should not appear in the same schedule table! */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave3_CollisionTbl_0[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave3_CollisionTbl_1[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Slave3_DiagTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblListType LinSchedule_Slave3_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM] = {
    [LINSCHCFG_TBL_IDX_NULL]        = {.tblIdx = LINSCHCFG_TBL_IDX_NULL,        .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_0]    = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_0,    .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = &linScheduleCfg_Slave3_NormalTbl[0],      .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave3_NormalTbl)     },
    [LINSCHCFG_TBL_IDX_COLLISION_0] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_0, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave3_CollisionTbl_0[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave3_CollisionTbl_0)},
    [LINSCHCFG_TBL_IDX_COLLISION_1] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_1, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Slave3_CollisionTbl_1[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Slave3_CollisionTbl_1)},
    [LINSCHCFG_TBL_IDX_DIAG]        = {.tblIdx = LINSCHCFG_TBL_IDX_DIAG,        .tblType = LINSCH_TBL_TYPE_DIAG,        .pScheduleTblInfo = &linScheduleCfg_Slave3_DiagTbl[0],        .frameNum = 2                                                               },
    [LINSCHCFG_TBL_IDX_SLEEP]       = {.tblIdx = LINSCHCFG_TBL_IDX_SLEEP,       .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
};

#endif
#endif

/*******************************************************************************
 * the functions
 ******************************************************************************/
