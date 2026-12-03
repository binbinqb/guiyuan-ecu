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

#ifndef _TOUCH_TAILGATE_H_
#define _TOUCH_TAILGATE_H_

/*! \brief Contains public interface to various functions related
 *         to the driver of TAILGATE module
 */

/******************************************************************************
 * the includes
 *****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "touch_drv.h"

/*! \addtogroup touch_tailgate
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * the defines
 *****************************************************************************/

/******************************************************************************
 * the typedefs
 *****************************************************************************/

/*! \brief Touch tailgate event type
 */
typedef enum
{
    TAILGATE_STATE_OFF = 0x00,
    TAILGATE_STATE_ON,
    TAILGATE_STATE_NEED_RECALI,
} TailgateDrv_StateType;

typedef struct
{
    uint8_t phase;
    uint32_t thr;
    uint32_t hyst;
    uint8_t onDebNum;
    uint8_t offDebNum;
    uint16_t onMaxNum;

    int32_t deltaThr;
} TailgateDrv_ElemCfgType;

typedef struct
{
    TailgateDrv_StateType state;
    int32_t raw;
    int32_t base;
    int32_t diff;
    uint16_t onCnt;
    uint16_t offCnt;

    int32_t diffMax;
    int32_t deltaCnt;
} TailgateDrv_ElemVarType;

typedef struct
{
    uint8_t elementNum;
    uint8_t autoDetectionEn;

    uint16_t onCntMin;
    uint16_t onCntMax;
    uint16_t onCntDiffThr;
    int32_t maxDiffPosThr;
    int32_t maxDiffNegThr;
    TailgateDrv_ElemCfgType *elemsCfg;
} TailgateDrv_WidgetCfgType;

typedef struct
{
    uint16_t event;
    uint16_t bothProxCnt;
    uint8_t filled;
    TailgateDrv_ElemVarType *elemsVar;
} TailgateDrv_WidgetVarType;

/*! \brief Definition of Touch tailgate driver configuration
 */
typedef struct
{
    uint8_t tailgatesNum;

    TailgateDrv_WidgetCfgType *tailgatesCfg;

    TailgateDrv_WidgetVarType *tailgatesVar;

    TouchDrv_CfgType *touchDrvCfg;
} TailgateDrv_CfgType;

/*! \brief Definition of Touch tailgate driver class
 */
typedef struct
{
    TouchDrvTypeType *touchDrv;
} TailgateDrvTypeType;

/******************************************************************************
 * the globals
 ******************************************************************************/

/******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initializes the Touch tailgate module
 *
 * This function initializes Touch tailgate driver by user configuration
 *
 * \param[in] obj : pointer to tailgate driver instance
 * \param[in] cfg : pointer to configuration structure
 */
void TailgateDrv_Init(TailgateDrvTypeType *obj, TailgateDrv_CfgType *cfg);

/*! \brief Polling Touch tailgate event state
 *
 * This function poll Touch tailgate event state
 *
 * \param[in] obj    : pointer to Touch tailgate driver instance
 * \param[in] cfg    : pointer to configuration structure
 * \param[out] state : state[0] for tailgate sensor0 state, 1 means sensor0 is in proximity state;
 *                     state[1] for tailgate sensor1 state, 1 means sensor1 is in proximity state;
 *                     state[2] for tailgate event state, refer to TailgateDrv_Event;
 *
 */
uint8_t TailgateDrv_Process(TailgateDrvTypeType *obj, TouchDrv_InfoType *info);

uint8_t TailgateDrv_GetTailgateEvent(TailgateDrvTypeType *obj, uint8_t tailgateIndex);

uint8_t TailgateDrv_GetTailgateElemState(TailgateDrvTypeType *obj, uint8_t tailgateIndex, uint8_t elemIndex);

/*! \brief Setting Touch tailgate driver configuration
 *
 * This function set Touch tailgate driver configuration
 *
 * \param[in] obj    : pointer to Touch tailgate driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void TailgateDrv_SetCfg(void *obj, uint8_t *cfg, uint32_t len);

/*! \brief Getting Touch tailgate driver configuration
 *
 * This function get Touch tailgate driver configuration
 *
 * \param[in] obj    : pointer to Touch tailgate driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void TailgateDrv_GetCfg(void *obj, uint8_t *cfg, uint32_t len);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif
