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

#ifndef _TOUCH_PROXIMITY_H_
#define _TOUCH_PROXIMITY_H_

/*! \brief Contains public interface to various functions related
 *         to the driver of PROXIMITY module
 */

/******************************************************************************
 * the includes
 *****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "touch_drv.h"

/*! \addtogroup touch_proximity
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

/*! \brief Touch proximity event type
 */
typedef enum
{
    PROXIMITY_STATE_OFF = 0x00,
    PROXIMITY_STATE_ON,
    PROXIMITY_STATE_NEED_RECALI,
} ProximityDrv_StateType;

typedef struct
{
    uint8_t phase;
    uint32_t thr;
    uint32_t hyst;
    uint8_t onDebNum;
    uint8_t offDebNum;
    uint16_t onMaxNum;
} ProximityDrv_ElemCfg;

typedef struct
{
    ProximityDrv_StateType state;
    int32_t raw;
    int32_t base;
    int32_t diff;
    uint16_t onCnt;
    uint16_t offCnt;
} ProximityDrv_ElemVarType;

typedef struct
{
    uint8_t elementNum;
    uint8_t autoDetectionEn;
    ProximityDrv_ElemCfg *elemsCfg;
} ProximityDrv_WidgetCfgType;

typedef struct
{
    ProximityDrv_StateType event;
    ProximityDrv_ElemVarType *elemsVar;
} ProximityDrv_WidgetVarType;

/*! \brief Definition of Touch proximity driver configuration
 */
typedef struct
{
    uint8_t proximityNum;

    ProximityDrv_WidgetCfgType *proximitysCfg;

    ProximityDrv_WidgetVarType *proximitysVar;

    TouchDrv_CfgType *touchDrvCfg;
} ProximityDrv_CfgType;

/*! \brief Definition of Touch proximity driver class
 */
typedef struct
{
    TouchDrvTypeType *touchDrv;
} ProximityDrvTypeType;

/******************************************************************************
 * the globals
 ******************************************************************************/

/******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initializes the Touch proximity module
 *
 * This function initializes Touch proximity driver by user configuration
 *
 * \param[in] obj : pointer to proximity driver instance
 * \param[in] cfg : pointer to configuration structure
 */
void ProximityDrv_Init(ProximityDrvTypeType *obj, ProximityDrv_CfgType *cfg);

/*! \brief Polling Touch proximity event state
 *
 * This function poll Touch proximity event state
 *
 * \param[in] obj    : pointer to Touch proximity driver instance
 * \param[in] cfg    : pointer to configuration structure
 * \param[out] state : state[0] for proximity sensor0 state, 1 means sensor0 is in proximity state;
 *                     state[1] for proximity sensor1 state, 1 means sensor1 is in proximity state;
 *                     state[2] for proximity event state, refer to ProximityDrv_StateType;
 *
 */
uint8_t ProximityDrv_Process(ProximityDrvTypeType *obj, TouchDrv_InfoType *info);

uint8_t ProximityDrv_GetProximityEvent(ProximityDrvTypeType *obj, uint8_t proximityIndex);

/*! \brief Setting Touch proximity driver configuration
 *
 * This function set Touch proximity driver configuration
 *
 * \param[in] obj    : pointer to Touch proximity driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void ProximityDrv_SetCfg(void *obj, uint8_t *cfg, uint32_t len);

/*! \brief Getting Touch proximity driver configuration
 *
 * This function get Touch proximity driver configuration
 *
 * \param[in] obj    : pointer to Touch proximity driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void ProximityDrv_GetCfg(void *obj, uint8_t *cfg, uint32_t len);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif
