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

#ifndef _TOUCH_ROTATION_H_
#define _TOUCH_ROTATION_H_

/*! \brief Contains public interface to various functions related
 *         to the driver of ROTATION module
 */

/******************************************************************************
 * the includes
 *****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "touch_drv.h"

/*! \addtogroup touch_rotation
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * the defines
 *****************************************************************************/
#define TOUCH_ROTATION_INVALIDE_COOR  (0x7FFF)
#define TOUCH_ROTATION_NEED_RECALI    (0x7FFE)
#define TOUCH_ROTATION_COOR_FULL      (3600U)

/******************************************************************************
 * the typedefs
 *****************************************************************************/

/*! \brief Touch rotation event type
 */

typedef enum
{
    ROTATION_STATE_OFF = 0x00,
    ROTATION_STATE_ON,
    ROTATION_STATE_NEED_RECALI,
} RotationDrv_StateType;

typedef struct
{
    uint8_t phase;
    uint32_t thr;
    uint32_t hyst;
    uint8_t onDebNum;
    uint8_t offDebNum;
    uint16_t onMaxNum;
} RotationDrv_ElemCfgType;

typedef struct
{
    RotationDrv_StateType state;
    int32_t raw;
    int32_t base;
    int32_t diff;
    uint16_t onCnt;
    uint16_t offCnt;
} RotationDrv_ElemVarType;

typedef struct
{
    uint8_t elementNum;
    uint8_t autoDetectionEn;
    RotationDrv_ElemCfgType *elemsCfg;
} RotationDrv_WidgetCfgType;

typedef struct
{
    uint16_t coor;
    RotationDrv_ElemVarType *elemsVar;
} RotationDrv_WidgetVarType;

/*! \brief Definition of Touch rotation driver configuration
 */
typedef struct
{
    uint8_t rotationsNum;

    RotationDrv_WidgetCfgType *rotationsCfg;

    RotationDrv_WidgetVarType *rotationsVar;

    TouchDrv_CfgType *touchDrvCfg;
} RotationDrv_CfgType;

/*! \brief Definition of Touch rotation driver class
 */
typedef struct
{
    TouchDrvTypeType *touchDrv;
} RotationDrvTypeType;

/******************************************************************************
 * the globals
 ******************************************************************************/

/******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initializes the Touch rotation module
 *
 * This function initializes Touch rotation driver by user configuration
 *
 * \param[in] obj : pointer to rotation driver instance
 * \param[in] cfg : pointer to configuration structure
 */
void RotationDrv_Init(RotationDrvTypeType *obj, RotationDrv_CfgType *cfg);

/*! \brief Polling Touch rotation event state
 *
 * This function poll Touch rotation event state
 *
 * \param[in] obj    : pointer to Touch rotation driver instance
 * \param[in] cfg    : pointer to configuration structure
 * \param[out] state : state[0] for rotation sensor0 state, 1 means sensor0 is in proximity state;
 *                     state[1] for rotation sensor1 state, 1 means sensor1 is in proximity state;
 *                     state[2] for rotation event state, refer to RotationDrv_StateType;
 *
 */
uint8_t RotationDrv_Process(RotationDrvTypeType *obj, TouchDrv_InfoType *info);

uint16_t RotationDrv_GetRotationCoor(RotationDrvTypeType *obj, uint8_t rotationIndex);

/*! \brief Setting Touch rotation driver configuration
 *
 * This function set Touch rotation driver configuration
 *
 * \param[in] obj    : pointer to Touch rotation driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void RotationDrv_SetCfg(void *obj, uint8_t *cfg, uint32_t len);

/*! \brief Getting Touch rotation driver configuration
 *
 * This function get Touch rotation driver configuration
 *
 * \param[in] obj    : pointer to Touch rotation driver instance
 * \param[in] cfg    : pointer to configuration data
 * \param[in] len    : configuration data length
 *
 */
void RotationDrv_GetCfg(void *obj, uint8_t *cfg, uint32_t len);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif
