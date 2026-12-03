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

#ifndef _LIN_SCH_CFG_MASTER_H_
#define _LIN_SCH_CFG_MASTER_H_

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
#if LINCFG_NODE_USED == LINCFG_NODE_MASTER
extern const LinSchedule_FrameAttributeType linScheduleCfg_Master_FrameAttribute[LINSCHCFG_PID_IDX_NUM];

extern const LinSchedule_ScheduleTblListType LinSchedule_Master_ScheduleTblList[LINSCHCFG_TBL_IDX_NUM];
#endif

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _LIN_STATE_MANAGER_H_ */
