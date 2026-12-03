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

#ifndef _LIN_SCH_CFG_H_
#define _LIN_SCH_CFG_H_

/*! \brief his file exports Lin state manager defnitions
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include "lin_schedule.h"

/*! \addtogroup lin_statemanager
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define GET_ATTRIBUTE_SIZE(a) \
    (sizeof((a)) / sizeof(LinSchedule_FrameAttributeType))

#define GET_GENERALITY_SIZE(a) \
    (sizeof((a)) / sizeof(Lin_FrameGeneralityType))

#define GET_SCHEDULETBL_FRAME_SIZE(a) \
    (sizeof((a)) / sizeof(LinSchedule_ScheduleTblInfoType))

#define GET_SCHEDULETBL_SIZE(a) \
    (sizeof((a)) / sizeof(LinSchedule_ScheduleTblListType))

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/* List of frames by user accord  */

typedef enum
{
    LINSCHCFG_TBL_IDX_NULL = 0,
    LINSCHCFG_TBL_IDX_NORMAL_0,

    LINSCHCFG_TBL_IDX_NORMAL_E0,
    LINSCHCFG_TBL_IDX_NORMAL_E1,

    LINSCHCFG_TBL_IDX_NORMAL_S0,
    LINSCHCFG_TBL_IDX_NORMAL_S1,

    LINSCHCFG_TBL_IDX_COLLISION_0,
    LINSCHCFG_TBL_IDX_COLLISION_1,

    LINSCHCFG_TBL_IDX_SPORADIC_0,
    LINSCHCFG_TBL_IDX_SPORADIC_1,

    LINSCHCFG_TBL_IDX_DIAG,
    LINSCHCFG_TBL_IDX_SLEEP,

    LINSCHCFG_TBL_IDX_NUM
} LinScheduleCfg_TblIdxType;

typedef enum
{
    /* User defined */
    LINSCHCFG_PID_IDX_MS1 = 0u,
    LINSCHCFG_PID_IDX_MC1,
    LINSCHCFG_PID_IDX_MS2,
    LINSCHCFG_PID_IDX_MC2,
    LINSCHCFG_PID_IDX_MS3,
    LINSCHCFG_PID_IDX_MC3,
    LINSCHCFG_PID_IDX_MS4,
    LINSCHCFG_PID_IDX_MC4,
    LINSCHCFG_PID_IDX_S1_S1,
    LINSCHCFG_PID_IDX_S1_C1,
    LINSCHCFG_PID_IDX_S1_S2,
    LINSCHCFG_PID_IDX_S1_C2,
    LINSCHCFG_PID_IDX_S1_S3,
    LINSCHCFG_PID_IDX_S1_C3,
    LINSCHCFG_PID_IDX_S1_S4,
    LINSCHCFG_PID_IDX_S1_C4,
    LINSCHCFG_PID_IDX_S2_S1,
    LINSCHCFG_PID_IDX_S2_C1,
    LINSCHCFG_PID_IDX_S2_S2,
    LINSCHCFG_PID_IDX_S2_C2,
    LINSCHCFG_PID_IDX_S2_S3,
    LINSCHCFG_PID_IDX_S2_C3,
    LINSCHCFG_PID_IDX_S2_S4,
    LINSCHCFG_PID_IDX_S2_C4,
    LINSCHCFG_PID_IDX_S3_S1,
    LINSCHCFG_PID_IDX_S3_C1,
    LINSCHCFG_PID_IDX_S3_S2,
    LINSCHCFG_PID_IDX_S3_C2,
    LINSCHCFG_PID_IDX_S3_S3,
    LINSCHCFG_PID_IDX_S3_C3,
    LINSCHCFG_PID_IDX_S3_S4,
    LINSCHCFG_PID_IDX_S3_C4,

    /* user defined Event frame */
    LINSCHCFG_PID_IDX_EVENT0_TRIGGER,
    LINSCHCFG_PID_IDX_EVENT1_TRIGGER,

    /* Fixed in the last space */
    LINSCHCFG_PID_IDX_MASTER_REQ,
    LINSCHCFG_PID_IDX_SLAVE_RESP,

    LINSCHCFG_PID_IDX_NUM
} LinScheduleCfg_PidIdxType;

/*******************************************************************************
 * the globals
 ******************************************************************************/
extern const LinSchedule_TblInfoType LinScheduleCfg_TblInfo;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _LIN_STATE_MANAGER_H_ */
