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

#include "touch_config.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/
const TouchDrv_PhaseCfgType g_touchPhaseCfg[APP_TOUCH_SCAN_PHASE_NUM] =
{
    /* phase0 config */
    {
        .phaseIndex = TOUCHDRV_Phase0,

        .tk00Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk01Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk02Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk03Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk04Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk05Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk06Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk07Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk08Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk09Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk10Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk11Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk12Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk13Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk14Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk15Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk16Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk17Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk18Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk19Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk20Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk21Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk22Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk23Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk24Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk25Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk26Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk27Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk28Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk29Func = TOUCHDRV_CSIO_FUNC_NONE,

        .afeMode = TOUCHDRV_SELF_LIGHT,
        .bitSel = 10,
        .cf = 15,
        .rf = 0,
        .rfEn = 0,
        .freq = 18,
        .num = TOUCHDRV_NSMP_256,
        .trst = 2,
        .td = 0, 
        
        .avgFltPosCoef = TOUCHDRV_FLT_COEF_4,
        .avgFltNegCoef = TOUCHDRV_FLT_COEF_2,

        
        .thr = 200,
        .thrHyst = TOUCHDRV_HYST_WEAK,
        .touchDebNum = 2,
        .noTouchDebNum = 2,

        .adcFltEn = 0,
        .adcFltWin = 0,
        .adcFltInCoef = 0,
        .adcFltUnderCoef = 0,
        .adcFltOverCoef = 0,
    },
    /* phase1 config */
    {
        .phaseIndex = TOUCHDRV_Phase1,

        .tk00Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk01Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk02Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk03Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk04Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk05Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk06Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk07Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk08Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk09Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk10Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk11Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk12Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk13Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk14Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk15Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk16Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk17Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk18Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk19Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk20Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk21Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk22Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk23Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk24Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk25Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk26Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk27Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk28Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk29Func = TOUCHDRV_CSIO_FUNC_NONE,

        .afeMode = TOUCHDRV_SELF_LIGHT,
        .bitSel = 10,
        .cf = 15,
        .rf = 0,
        .rfEn = 0,
        .freq = 18,
        .num = TOUCHDRV_NSMP_256,
        .trst = 2,
        .td = 0, 
        
        .avgFltPosCoef = TOUCHDRV_FLT_COEF_4,
        .avgFltNegCoef = TOUCHDRV_FLT_COEF_2,
        
        
        .thr = 200,
        .thrHyst = TOUCHDRV_HYST_WEAK,
        .touchDebNum = 2,
        .noTouchDebNum = 2,

        .adcFltEn = 0,
        .adcFltWin = 0,
        .adcFltInCoef = 0,
        .adcFltUnderCoef = 0,
        .adcFltOverCoef = 0,
    },
    /* phase2 config */
    {
        .phaseIndex = TOUCHDRV_Phase2,

        .tk00Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk01Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk02Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk03Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk04Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk05Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk06Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk07Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk08Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk09Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk10Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk11Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk12Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk13Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk14Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk15Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk16Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk17Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk18Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk19Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk20Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk21Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk22Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk23Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk24Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk25Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk26Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk27Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk28Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk29Func = TOUCHDRV_CSIO_FUNC_NONE,

        .afeMode = TOUCHDRV_SELF_LIGHT,
        .bitSel = 10,
        .cf = 15,
        .rf = 0,
        .rfEn = 0,
        .freq = 18,
        .num = TOUCHDRV_NSMP_256,
        .trst = 2,
        .td = 0, 
        
        .avgFltPosCoef = TOUCHDRV_FLT_COEF_4,
        .avgFltNegCoef = TOUCHDRV_FLT_COEF_2,
        
        .thr = 200,
        .thrHyst = TOUCHDRV_HYST_WEAK,
        .touchDebNum = 2,
        .noTouchDebNum = 2,

        .adcFltEn = 0,
        .adcFltWin = 0,
        .adcFltInCoef = 0,
        .adcFltUnderCoef = 0,
        .adcFltOverCoef = 0,
    },
};

TouchDrv_CfgType g_touchCfg =
{
    .phaseCfg = g_touchPhaseCfg,
    .phaseCfgNum = APP_TOUCH_SCAN_PHASE_NUM,
    
    .irqEn = TOUCHDRV_IRQ_CONVDONE_EN,
    .scanPeriod = 20,
    .dozeMul = TOUCHDRV_DOZE_MUL_BYPASS,
    .sensingPhaseSel = TOUCHDRV_Phase0_MASK | TOUCHDRV_Phase1_MASK | TOUCHDRV_Phase2_MASK,
    .autoDetectionPhaseSel = TOUCHDRV_PhaseNone_MASK,
    .ndPhaseSel = TOUCHDRV_PhaseNone_MASK,
    .touchAndSel = TOUCHDRV_PhaseNone_MASK,
    .noTouchAndSel = TOUCHDRV_PhaseNone_MASK,
};

TouchDrv_CfgType g_touchCfg2 =
{
    .phaseCfg = g_touchPhaseCfg,
    .phaseCfgNum = APP_TOUCH_SCAN_PHASE_NUM,
    
    .irqEn = TOUCHDRV_IRQ_TOUCH_EN,
    .scanPeriod = 10,
    .dozeMul = TOUCHDRV_DOZE_MUL_8,
    .sensingPhaseSel = TOUCHDRV_Phase0_MASK | TOUCHDRV_Phase1_MASK | TOUCHDRV_Phase2_MASK,
    .autoDetectionPhaseSel = TOUCHDRV_Phase0_MASK | TOUCHDRV_Phase1_MASK | TOUCHDRV_Phase2_MASK,
    .ndPhaseSel = TOUCHDRV_PhaseNone_MASK,
    .touchAndSel = TOUCHDRV_PhaseNone_MASK,
    .noTouchAndSel = TOUCHDRV_PhaseNone_MASK,
};

/* Touch config for parallelly auto-detection in low-power mode */
const TouchDrv_PhaseCfgType g_touchPhaseCfg1[APP_TOUCH_SCAN_PHASE_NUM] =
{
    /* phase0 config */
    {
        .phaseIndex = TOUCHDRV_Phase0,

        .tk00Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk01Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk02Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk03Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk04Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk05Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk06Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk07Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk08Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk09Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk10Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk11Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk12Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk13Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk14Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk15Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk16Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk17Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk18Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk19Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk20Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk21Func = TOUCHDRV_CSIO_FUNC_INPUT,
        .tk22Func = TOUCHDRV_CSIO_FUNC_GND,
        .tk23Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk24Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk25Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk26Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk27Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk28Func = TOUCHDRV_CSIO_FUNC_NONE,
        .tk29Func = TOUCHDRV_CSIO_FUNC_NONE,

        .afeMode = TOUCHDRV_SELF_LIGHT,
        .bitSel = 10,
        .cf = 15,
        .rf = 0,
        .rfEn = 0,
        .freq = 18,
        .num = TOUCHDRV_NSMP_256,
        .trst = 2,
        .td = 0, 
        
        .avgFltPosCoef = TOUCHDRV_FLT_COEF_4,
        .avgFltNegCoef = TOUCHDRV_FLT_COEF_2,

        
        .thr = 200,
        .thrHyst = TOUCHDRV_HYST_WEAK,
        .touchDebNum = 2,
        .noTouchDebNum = 2,

        .adcFltEn = 0,
        .adcFltWin = 0,
        .adcFltInCoef = 0,
        .adcFltUnderCoef = 0,
        .adcFltOverCoef = 0,
    },
};
TouchDrv_CfgType g_touchCfg1 =
{
    .phaseCfg = g_touchPhaseCfg1,
    .phaseCfgNum = 1,
    
    .irqEn = TOUCHDRV_IRQ_TOUCH_EN,
    .scanPeriod = 10,
    .dozeMul = TOUCHDRV_DOZE_MUL_8,
    .sensingPhaseSel = TOUCHDRV_Phase0_MASK,
    .autoDetectionPhaseSel = TOUCHDRV_Phase0_MASK,
    .ndPhaseSel = TOUCHDRV_PhaseNone_MASK,
    .touchAndSel = TOUCHDRV_PhaseNone_MASK,
    .noTouchAndSel = TOUCHDRV_PhaseNone_MASK,
};
/*******************************************************************************
 * the functions
 ******************************************************************************/
