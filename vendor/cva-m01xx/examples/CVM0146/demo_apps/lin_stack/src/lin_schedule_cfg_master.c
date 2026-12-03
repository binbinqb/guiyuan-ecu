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

#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
const LinSchedule_FrameAttributeType linScheduleCfg_Master_FrameAttribute[LINSCHCFG_PID_IDX_NUM] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameCtrl = LIN_FRAME_CTRL_NO_ACTION },

 /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT1_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER},

 /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_PUBLISH   },
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP,     .frameType = LIN_FRAME_TYPE_DIAG,          .frameCtrl = LIN_FRAME_CTRL_SUBSCRIBER}
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_NormalTbl[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,   .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C2, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_NormalTbl_E0[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC1,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MS4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_MC4,            .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_EVENT0_TRIGGER, .frameType = LIN_FRAME_TYPE_EVENT_TRIGGER, .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_COLLISION_0},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4,          .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL   },
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_NormalTbl_S0[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1,      .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_MS2,      .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_MC2,      .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_MS3,      .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_MC3,      .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S2,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C2,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S3,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C2,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S3,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCH_FRAMEID_IDX_INVALID, .frameType = LIN_FRAME_TYPE_SPORADIC,      .frameSlotTick = 10, .linkTblIdx = LINSCHCFG_TBL_IDX_SPORADIC_0},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C3,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S1,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  },
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C1,    .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL  }
};

/* Event - Trigger Frame */
/* Notice: the master node cannot be published of an event-triggered frame! */
/* Notice: event-triggered frames and their associated frames should not appear in the same schedule table! */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_CollisionTbl_0[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S2_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S3_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_C3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_CollisionTbl_1[] = {
  /* Event frame, according to the actual usage */
    {.pidIdx = LINSCHCFG_PID_IDX_S3_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S2_C4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_S1_S4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

/* Sporadic Frame */
/* Notice: all associated frame shoule be published by master node */
/* If sporadic table N is exist, define the N number of sporadic tables  */
const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_SporadicTbl_0[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MS1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MS3, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_SporadicTbl_1[] = {
    {.pidIdx = LINSCHCFG_PID_IDX_MC1, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MS4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_MC4, .frameType = LIN_FRAME_TYPE_UNCONDITIONAL, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_DiagTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
    {.pidIdx = LINSCHCFG_PID_IDX_SLAVE_RESP, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL}
};

const LinSchedule_ScheduleTblInfoType linScheduleCfg_Master_GotoSleepTbl[] = {
  /* Diag frame */
    {.pidIdx = LINSCHCFG_PID_IDX_MASTER_REQ, .frameType = LIN_FRAME_TYPE_DIAG, .frameSlotTick = 10, .linkTblIdx = LINSCH_SCHEDULE_TABLE_NULL},
};

const LinSchedule_ScheduleTblListType LinSchedule_Master_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM] = {
    [LINSCHCFG_TBL_IDX_NULL]        = {.tblIdx = LINSCHCFG_TBL_IDX_NULL,        .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_0]    = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_0,    .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = &linScheduleCfg_Master_NormalTbl[0],      .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_NormalTbl)     },
    [LINSCHCFG_TBL_IDX_NORMAL_E0]   = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_E0,   .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = linScheduleCfg_Master_NormalTbl_E0,       .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_NormalTbl_E0)  },
    [LINSCHCFG_TBL_IDX_NORMAL_E1]   = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_E1,   .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_NORMAL_S0]   = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_S0,   .tblType = LINSCH_TBL_TYPE_NORM,        .pScheduleTblInfo = linScheduleCfg_Master_NormalTbl_S0,       .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_NormalTbl_S0)  },
    [LINSCHCFG_TBL_IDX_NORMAL_S1]   = {.tblIdx = LINSCHCFG_TBL_IDX_NORMAL_S1,   .tblType = LINSCH_TBL_TYPE_NULL,        .pScheduleTblInfo = NULL,                                     .frameNum = 0                                                               },
    [LINSCHCFG_TBL_IDX_COLLISION_0] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_0, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Master_CollisionTbl_0[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_CollisionTbl_0)},
    [LINSCHCFG_TBL_IDX_COLLISION_1] = {.tblIdx = LINSCHCFG_TBL_IDX_COLLISION_1, .tblType = LINSCH_TBL_TYPE_COLL_RESOLV, .pScheduleTblInfo = &linScheduleCfg_Master_CollisionTbl_1[0], .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_CollisionTbl_1)},
    [LINSCHCFG_TBL_IDX_SPORADIC_0]  = {.tblIdx = LINSCHCFG_TBL_IDX_SPORADIC_0,  .tblType = LINSCH_TBL_TYPE_SPORADIC,    .pScheduleTblInfo = &linScheduleCfg_Master_SporadicTbl_0[0],  .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_SporadicTbl_0) },
    [LINSCHCFG_TBL_IDX_SPORADIC_1]  = {.tblIdx = LINSCHCFG_TBL_IDX_SPORADIC_1,  .tblType = LINSCH_TBL_TYPE_SPORADIC,    .pScheduleTblInfo = &linScheduleCfg_Master_SporadicTbl_1[0],  .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_SporadicTbl_1) },
    [LINSCHCFG_TBL_IDX_DIAG]        = {.tblIdx = LINSCHCFG_TBL_IDX_DIAG,        .tblType = LINSCH_TBL_TYPE_DIAG,        .pScheduleTblInfo = &linScheduleCfg_Master_DiagTbl[0],        .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_DiagTbl)       },
    [LINSCHCFG_TBL_IDX_SLEEP]       = {.tblIdx = LINSCHCFG_TBL_IDX_SLEEP,       .tblType = LINSCH_TBL_TYPE_GO_TO_SLEEP, .pScheduleTblInfo = &linScheduleCfg_Master_GotoSleepTbl[0],   .frameNum = GET_SCHEDULETBL_FRAME_SIZE(linScheduleCfg_Master_GotoSleepTbl)  },
};
#endif

/*******************************************************************************
 * the functions
 ******************************************************************************/
