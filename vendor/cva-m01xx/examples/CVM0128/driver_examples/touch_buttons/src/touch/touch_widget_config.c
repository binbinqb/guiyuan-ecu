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

/******************************************************************************
 * the includes
 *****************************************************************************/

#include "touch_widget_config.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

/* button config */
ButtonDrv_ElemCfgType g_button0ElementsCfg[TOUCH_BUTTON0_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase0,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16, 
        .baseFltNegCoef = 256, 
    },
};

ButtonDrv_ElemVarType g_button0ElementsVar[TOUCH_BUTTON0_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button1ElementsCfg[TOUCH_BUTTON1_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase1,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16, 
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button1ElementsVar[TOUCH_BUTTON1_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button2ElementsCfg[TOUCH_BUTTON2_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase2,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button2ElementsVar[TOUCH_BUTTON2_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button3ElementsCfg[TOUCH_BUTTON3_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase3,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button3ElementsVar[TOUCH_BUTTON3_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button4ElementsCfg[TOUCH_BUTTON4_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase4,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button4ElementsVar[TOUCH_BUTTON4_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button5ElementsCfg[TOUCH_BUTTON5_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase5,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button5ElementsVar[TOUCH_BUTTON5_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button6ElementsCfg[TOUCH_BUTTON6_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase6,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button6ElementsVar[TOUCH_BUTTON6_ELEMENT_NUM];

ButtonDrv_ElemCfgType g_button7ElementsCfg[TOUCH_BUTTON7_ELEMENT_NUM] =
{
    {
        .phase = TOUCHDRV_Phase7,
        .thr = 200,
        .hyst = 20,
        .onDebNum = 2,
        .offDebNum = 2,
        .onMaxNum = 0,
        .rawFltCoef = 1024,
        .baseFltPosCoef = 16,
        .baseFltNegCoef = 256,
    },
};

ButtonDrv_ElemVarType g_button7ElementsVar[TOUCH_BUTTON7_ELEMENT_NUM];

ButtonDrv_WidgetCfgType g_buttonsCfg[TOUCH_BUTTON_NUM] =
{
    {
        .elementNum = TOUCH_BUTTON0_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button0ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON1_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button1ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON2_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button2ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON3_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button3ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON4_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button4ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON5_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button5ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON6_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button6ElementsCfg,
    },
    {
        .elementNum = TOUCH_BUTTON7_ELEMENT_NUM,
        .autoDetectionEn = false,
        .elemsCfg = g_button7ElementsCfg,
    },
};

ButtonDrv_WidgetVarType g_buttonsVar[TOUCH_BUTTON_NUM] =
{
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button0ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button1ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button2ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button3ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button4ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button5ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button6ElementsVar,
    },
    {
        .event = BUTTON_STATE_OFF,
        .elemsVar = g_button7ElementsVar,
    },
};

ButtonDrv_CfgType g_button_cfg =
{
    .buttonNum = TOUCH_BUTTON_NUM,
    .buttonsCfg = g_buttonsCfg,
    .buttonsVar = g_buttonsVar,
    .touchDrvCfg = &g_touchCfg,
};


/*******************************************************************************
 * the functions
 ******************************************************************************/
