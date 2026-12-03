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

#ifndef _LIN_SCH_CFG_SLAVE_H_
#define _LIN_SCH_CFG_SLAVE_H_

/*! \brief his file exports Lin state manager defnitions
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "lin_schedule_cfg.h"

/*! \addtogroup lin_statemanager
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/



/*******************************************************************************
 * the globals
 ******************************************************************************/
#if LINCFG_CH0_USED == LINCFG_CH_ACTIVE

extern const LinSchedule_FrameAttributeType linScheduleCfg_Slave0_FrameAttribute[LINSCHCFG_PID_IDX_NUM];

extern const LinSchedule_ScheduleTblListType LinSchedule_Slave0_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM];

#endif

#if LINCFG_CH1_USED == LINCFG_CH_ACTIVE

extern const LinSchedule_FrameAttributeType linScheduleCfg_Slave1_FrameAttribute[LINSCHCFG_PID_IDX_NUM];

extern const LinSchedule_ScheduleTblListType LinSchedule_Slave1_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM];

#endif

#if LINCFG_CH2_USED == LINCFG_CH_ACTIVE

extern const LinSchedule_FrameAttributeType linScheduleCfg_Slave2_FrameAttribute[LINSCHCFG_PID_IDX_NUM];

extern const LinSchedule_ScheduleTblListType LinSchedule_Slave2_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM];

#endif

#if LINCFG_CH3_USED == LINCFG_CH_ACTIVE

extern const LinSchedule_FrameAttributeType linScheduleCfg_Slave3_FrameAttribute[LINSCHCFG_PID_IDX_NUM];

extern const LinSchedule_ScheduleTblListType LinSchedule_Slave3_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM];

#endif

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _LIN_STATE_MANAGER_H_ */
