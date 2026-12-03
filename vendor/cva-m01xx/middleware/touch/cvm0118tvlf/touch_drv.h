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

#ifndef _TOUCH_DRV_H_
#define _TOUCH_DRV_H_

/*! \brief Contains public interface to various functions related
 *         to the driver of TOUCH module
 */

/******************************************************************************
 * the includes
 *****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*! \addtogroup touch_drv
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 * the defines
 *****************************************************************************/
#define TOUCH_SCAN_PHASE_NUM        (8)

#define TOUCHDRV_IS_IRQ_READY(x)    ((x) & 0x0001)
#define TOUCHDRV_IS_IRQ_CLOSE(x)    ((x) & 0x0002)
#define TOUCHDRV_IS_IRQ_FAR(x)      ((x) & 0x0004)
#define TOUCHDRV_IS_IRQ_COMPDONE(x) ((x) & 0x0008)
#define TOUCHDRV_IS_IRQ_CONVDONE(x) ((x) & 0x0010)
#define TOUCHDRV_IS_IRQ_PROG0(x)    ((x) & 0x0020)
#define TOUCHDRV_IS_IRQ_PROG1(x)    ((x) & 0x0040)
#define TOUCHDRV_IS_IRQ_PROG2(x)    ((x) & 0x0080)
#define TOUCHDRV_IS_IRQ_CLOSEAND(x) ((x) & 0x0100)
#define TOUCHDRV_IS_IRQ_FARAND(x)   ((x) & 0x0200)

#define TOUCHDRV_UNUSED(p)          ((void)(p))

#define TOUCHDRV_BIT_MASK32(n)      ((uint8_t)1 << (n))

/******************************************************************************
 * the typedefs
 *****************************************************************************/

/*! \brief Touch delay interface function pointer prototype
 */
typedef void (*touchIfDelay)(uint32_t Delay);

/*! \brief Touch reg access interface function pointer prototype
 */
typedef int32_t(*touchIfRegAcess)(uint16_t regAddr, uint8_t *buff, uint32_t size);

/*! \brief Touch irq interface function pointer prototype
 */
typedef uint8_t(*touchIfIrqLevel)(void);

/*! \brief Touch communication interface function pointer prototype
 */
typedef int8_t(*touchIfTx)(uint8_t *packet, uint16_t len);

/*! \brief Touch Phase index
 */
typedef enum
{
    TOUCHDRV_PHASE0 = 0,    /*!< Phase0.*/
    TOUCHDRV_PHASE1 = 1,    /*!< Phase1.*/
    TOUCHDRV_PHASE2 = 2,    /*!< Phase2.*/
    TOUCHDRV_PHASE3 = 3,    /*!< Phase3.*/
    TOUCHDRV_PHASE4 = 4,    /*!< Phase4.*/
    TOUCHDRV_PHASE5 = 5,    /*!< Phase5.*/
    TOUCHDRV_PHASE6 = 6,    /*!< Phase6.*/
    TOUCHDRV_PHASE7 = 7,    /*!< Phase7.*/
} TouchDrv_PhaseType;

/*! \brief Touch Phase mask
 */
typedef enum
{
    TOUCHDRV_PHASENone_MASK = 0x00,                     /*!< Phase-none mask.*/
    TOUCHDRV_PHASE0_MASK    = TOUCHDRV_BIT_MASK32(0),   /*!< Phase0 mask.*/
    TOUCHDRV_PHASE1_MASK    = TOUCHDRV_BIT_MASK32(1),   /*!< Phase1 mask.*/
    TOUCHDRV_PHASE2_MASK    = TOUCHDRV_BIT_MASK32(2),   /*!< Phase2 mask.*/
    TOUCHDRV_PHASE3_MASK    = TOUCHDRV_BIT_MASK32(3),   /*!< Phase3 mask.*/
    TOUCHDRV_PHASE4_MASK    = TOUCHDRV_BIT_MASK32(4),   /*!< Phase4 mask.*/
    TOUCHDRV_PHASE5_MASK    = TOUCHDRV_BIT_MASK32(5),   /*!< Phase5 mask.*/
    TOUCHDRV_PHASE6_MASK    = TOUCHDRV_BIT_MASK32(6),   /*!< Phase6 mask.*/
    TOUCHDRV_PHASE7_MASK    = TOUCHDRV_BIT_MASK32(7),   /*!< Phase7 mask.*/
    TOUCHDRV_PHASEAll_MASK  = 0xFF,                     /*!< Phase-all mask.*/
} TouchDrv_PhaseMaskType;

/*! \brief Touch driver status.
 */
typedef enum
{
    /* Generic error codes */
    TOUCHDRV_STATUS_SUCCESS     = 0x000U, /*!< Generic operation success status */
    TOUCHDRV_STATUS_ERROR       = 0x001U, /*!< Generic operation failure status */
    TOUCHDRV_STATUS_BUSY        = 0x002U, /*!< Generic operation busy status */
    TOUCHDRV_STATUS_TIMEOUT     = 0x003U, /*!< Generic operation timeout status */
    TOUCHDRV_STATUS_UNSUPPORTED = 0x004U, /*!< Generic operation unsupported status */
} TouchDrv_StatusType;

/*! \brief Touch CSIO pad function
 */
typedef enum
{
    TOUCHDRV_CSIO_FUNC_HZ    = 0x04u,   /*!< CSIO function for High-Z.*/
    TOUCHDRV_CSIO_FUNC_INPUT = 0x05u,   /*!< CSIO function for Input.*/
    TOUCHDRV_CSIO_FUNC_SHD   = 0x06u,   /*!< CSIO function for Shielding.*/
    TOUCHDRV_CSIO_FUNC_GND   = 0x07u,   /*!< CSIO function for Gnd.*/
} TouchDrv_CsioFuncType;

/*! \brief Touch Sampling frequency
 */
typedef enum
{
    TOUCHDRV_FREQ_416KHZ = 0x00u,       /*!< Sampling frequency for 416KHz.*/
    TOUCHDRV_FREQ_250KHZ,               /*!< Sampling frequency for 250KHz.*/
    TOUCHDRV_FREQ_138KHZ,               /*!< Sampling frequency for 138KHz.*/
    TOUCHDRV_FREQ_73KHZ,                /*!< Sampling frequency for 73KHz.*/
    TOUCHDRV_FREQ_37KHZ,                /*!< Sampling frequency for 37KHz.*/
    TOUCHDRV_FREQ_19KHZ,                /*!< Sampling frequency for 19KHz.*/
    TOUCHDRV_FREQ_9KHZ,                 /*!< Sampling frequency for 9KHz.*/
    TOUCHDRV_FREQ_4KHZ,                 /*!< Sampling frequency for 4KHz.*/
    TOUCHDRV_FREQ_2KHZ,                 /*!< Sampling frequency for 2KHz.*/
} TouchDrv_FreqType;

/*! \brief Touch Sampling number
 */
typedef enum
{
    TOUCHDRV_SAMPLE_NUM_8 = 0x00u,      /*!< Sampling number for 8.*/
    TOUCHDRV_SAMPLE_NUM_16,             /*!< Sampling number for 16.*/
    TOUCHDRV_SAMPLE_NUM_32,             /*!< Sampling number for 32.*/
    TOUCHDRV_SAMPLE_NUM_64,             /*!< Sampling number for 64.*/
    TOUCHDRV_SAMPLE_NUM_128,            /*!< Sampling number for 128.*/
    TOUCHDRV_SAMPLE_NUM_256,            /*!< Sampling number for 256.*/
    TOUCHDRV_SAMPLE_NUM_512,            /*!< Sampling number for 512.*/
    TOUCHDRV_SAMPLE_NUM_1024,           /*!< Sampling number for 1024.*/
} TouchDrv_SampleNumType;

/*! \brief Touch Feedback capacitance
 */
typedef enum
{
    TOUCHDRV_CF_0_55_PF = 0x00u,        /*!< Feedback capacitance for 0.55pF.*/
    TOUCHDRV_CF_1_10_PF,                /*!< Feedback capacitance for 1.10pF.*/
    TOUCHDRV_CF_1_65_PF,                /*!< Feedback capacitance for 1.65pF.*/
    TOUCHDRV_CF_2_20_PF,                /*!< Feedback capacitance for 2.20pF.*/
    TOUCHDRV_CF_3_30_PF,                /*!< Feedback capacitance for 3.30pF.*/
    TOUCHDRV_CF_3_85_PF,                /*!< Feedback capacitance for 3.85pF.*/
    TOUCHDRV_CF_4_40_PF,                /*!< Feedback capacitance for 4.40pF.*/
    TOUCHDRV_CF_4_95_PF,                /*!< Feedback capacitance for 4.95pF.*/
    TOUCHDRV_CF_5_50_PF,                /*!< Feedback capacitance for 5.50pF.*/
    TOUCHDRV_CF_6_05_PF,                /*!< Feedback capacitance for 6.05pF.*/
    TOUCHDRV_CF_6_60_PF,                /*!< Feedback capacitance for 6.60pF.*/
    TOUCHDRV_CF_7_15_PF,                /*!< Feedback capacitance for 7.15pF.*/
    TOUCHDRV_CF_8_25_PF,                /*!< Feedback capacitance for 8.25pF.*/
    TOUCHDRV_CF_8_80_PF,                /*!< Feedback capacitance for 8.80pF.*/
    TOUCHDRV_CF_9_35_PF,                /*!< Feedback capacitance for 9.35pF.*/
    TOUCHDRV_CF_9_90_PF,                /*!< Feedback capacitance for 9.90pF.*/
} TouchDrv_CfType;

/*! \brief Touch Auto-Detection filter coefficient
 */
typedef enum
{
    TOUCHDRV_FLT_COEF_BYPASS = 0x00u,   /*!< Auto-Detection filter bypass.*/
    TOUCHDRV_FLT_COEF_1,                /*!< Auto-Detection filter intensity 1.*/
    TOUCHDRV_FLT_COEF_2,                /*!< Auto-Detection filter intensity 2.*/
    TOUCHDRV_FLT_COEF_3,                /*!< Auto-Detection filter intensity 3.*/
    TOUCHDRV_FLT_COEF_4,                /*!< Auto-Detection filter intensity 4.*/
    TOUCHDRV_FLT_COEF_5,                /*!< Auto-Detection filter intensity 5.*/
    TOUCHDRV_FLT_COEF_6,                /*!< Auto-Detection filter intensity 6.*/
    TOUCHDRV_FLT_COEF_7,                /*!< Auto-Detection filter intensity 7.*/
} TouchDrv_FltCoefType;

/*! \brief Touch Auto-Detection debounce number
 */
typedef enum
{
    TOUCHDRV_DEB_NUM_1 = 0x00u,         /*!< Auto-Detection debounce bypass.*/
    TOUCHDRV_DEB_NUM_2,                 /*!< Auto-Detection debounce number: 2.*/
    TOUCHDRV_DEB_NUM_4,                 /*!< Auto-Detection debounce number: 4.*/
    TOUCHDRV_DEB_NUM_8,                 /*!< Auto-Detection debounce number: 8.*/
} TouchDrv_DebNumType;

/*! \brief Touch Auto-Detection threshold factor
 */
typedef enum
{
    TOUCHDRV_FACTOR_1 = 0x00u,          /*!< Auto-Detection threshold factor: 1.*/
    TOUCHDRV_FACTOR_2,                  /*!< Auto-Detection threshold factor: 2.*/
    TOUCHDRV_FACTOR_4,                  /*!< Auto-Detection threshold factor: 4.*/
    TOUCHDRV_FACTOR_8,                  /*!< Auto-Detection threshold factor: 8.*/
    TOUCHDRV_FACTOR_16,                 /*!< Auto-Detection threshold factor: 16.*/
    TOUCHDRV_FACTOR_32,                 /*!< Auto-Detection threshold factor: 32.*/
    TOUCHDRV_FACTOR_64,                 /*!< Auto-Detection threshold factor: 64.*/
} TouchDrv_ThrFactorType;

/*! \brief Touch Auto-Detection hysteresis intensity
 */
typedef enum
{
    TOUCHDRV_HYST_BYPASS = 0x00u,       /*!< Auto-Detection hysteresis bypass.*/
    TOUCHDRV_HYST_WEAK,                 /*!< Auto-Detection hysteresis intensity: weak.*/
    TOUCHDRV_HYST_MEDIUM,               /*!< Auto-Detection hysteresis intensity: medium.*/
    TOUCHDRV_HYST_STRONG,               /*!< Auto-Detection hysteresis intensity: strong.*/
} TouchDrv_HystCoefType;

/*! \brief Touch Auto-Detection doze mode scan period multiple
 */
typedef enum
{
    TOUCHDRV_DOZE_MUL_BYPASS = 0x00u,   /*!< Auto-Detection doze mode bypass.*/
    TOUCHDRV_DOZE_MUL_2,                /*!< Auto-Detection doze mode scan period multiple equal 2.*/
    TOUCHDRV_DOZE_MUL_4,                /*!< Auto-Detection doze mode scan period multiple equal 4.*/
    TOUCHDRV_DOZE_MUL_8,                /*!< Auto-Detection doze mode scan period multiple equal 8.*/
    TOUCHDRV_DOZE_MUL_16,               /*!< Auto-Detection doze mode scan period multiple equal 16.*/
    TOUCHDRV_DOZE_MUL_32,               /*!< Auto-Detection doze mode scan period multiple equal 32.*/
    TOUCHDRV_DOZE_MUL_64,               /*!< Auto-Detection doze mode scan period multiple equal 64.*/
} TouchDrv_DozeMulType;

/*! \brief Touch fsm command.
 */
typedef enum
{
    TOUCHDRV_HOST_START = 0x00u,        /*!< Start Scan. */
    TOUCHDRV_HOST_RESET,                /*!< Reset. */
    TOUCHDRV_HOST_COMP,                 /*!< Auto calibraiton. */
    TOUCHDRV_HOST_ENTER_SLEEP,          /*!< Enter sleep. */
    TOUCHDRV_HOST_EXITS_SLEEP,          /*!< Exit sleep. */
    TOUCHDRV_HOST_IDLE,                 /*!< Idle. */
    TOUCHDRV_HOST_SCAN,                 /*!< Scan. */
    TOUCHDRV_HOST_MAX,
} TouchDrv_HostCmdType;

/*! \brief Touch sampling mode.
 */
typedef enum
{
    TOUCHDRV_AUTO_MODE,                 /*!< Auto mode. */
} TouchDrv_ModeType;

/*! \brief Touch sensing mode.
 */
typedef enum
{
    TOUCHDRV_SELF_LIGHT = 0x00u,        /*!< Sensing method for self-light. */
} TouchDrv_SenseMethodType;

/*! \brief Touch fsm state.
 */
typedef enum
{
    TOUCHDRV_FSM_STATE_INIT = 0x00u,    /*!< Touch FSM state: inited. */
    TOUCHDRV_FSM_STATE_IDLE,            /*!< Touch FSM state: idle. */
    TOUCHDRV_FSM_STATE_BRANCH,          /*!< Touch FSM state: branch. */
    TOUCHDRV_FSM_STATE_COMPENSATION,    /*!< Touch FSM state: auto-calibrating. */
    TOUCHDRV_FSM_STATE_SENSING,         /*!< Touch FSM state: sensing. */
    TOUCHDRV_FSM_STATE_SUSPEND,         /*!< Touch FSM state: suspending. */
    TOUCHDRV_FSM_STATE_SLEEP,           /*!< Touch FSM state: sleeping. */
} TouchDrv_FsmStateType;

/*! \brief Touch work state.
 */
typedef enum
{
    TOUCHDRV_WORK_STATE_NULL = 0x00u,   /*!< Touch work state: default. */
    TOUCHDRV_WORK_STATE_INITED,         /*!< Touch work state: inited. */
    TOUCHDRV_WORK_STATE_CALIING,        /*!< Touch work state: calibrating. */
    TOUCHDRV_WORK_STATE_CALIED,         /*!< Touch work state: calibrated. */
    TOUCHDRV_WORK_STATE_READY,          /*!< Touch work state: ready-to-work. */
    TOUCHDRV_WORK_STATE_SENSING,        /*!< Touch work state: sensing. */
    TOUCHDRV_WORK_STATE_SLEEP,          /*!< Touch work state: sleeping. */
} TouchDrv_WorkStateType;

/*! \brief Touch IRQ enable.
 */
typedef enum
{
    TOUCHDRV_IRQ_DISABLE       = 0x0000,    /*!< Touch interrupt request: none. */
    TOUCHDRV_IRQ_TOUCH_EN      = 0x0002,    /*!< Touch interrupt request: any phase change to touch state from no-touch state. */
    TOUCHDRV_IRQ_NOTOUCH_EN    = 0x0004,    /*!< Touch interrupt request: any phase change to no-touch state from touch state. */
    TOUCHDRV_IRQ_COMPDONE_EN   = 0x0008,    /*!< Touch interrupt request: auto-calibration done. */
    TOUCHDRV_IRQ_CONVDONE_EN   = 0x0010,    /*!< Touch interrupt request: sampling done. */
    TOUCHDRV_IRQ_TOUCHAND_EN   = 0x0100,    /*!< Touch interrupt request: all phase change to touch state from no-touch state. */
    TOUCHDRV_IRQ_NOTOUCHAND_EN = 0x0200,    /*!< Touch interrupt request: all phase change to no-touch state from touch state. */
} TouchDrv_IrqEnType;

/*! \brief Definition of touch interface
 */
typedef struct
{
    touchIfDelay     touchIfDelayFun;     /*!< Touch driver interface for delay function. */
    touchIfRegAcess  touchIfWriteRegFun;  /*!< Touch driver interface for write-register function. */
    touchIfRegAcess  touchIfReadRegFun;   /*!< Touch driver interface for read-register function. */
    touchIfIrqLevel  touchIfIrqLevelFun;  /*!< Touch driver interface for irq-level function. */
    touchIfTx        touchIfTxFun;        /*!< Touch driver interface for trx function. */
} TouchDrv_IfHubType;

/*! \brief Definition of touch driver variable
 */
typedef struct _TouchDrv_Var_
{
    uint8_t             discardCnt;    /*!< Discard counter. */
    TouchDrv_WorkStateType workState;     /*!< Touch work state. */
} TouchDrv_VarType;

/*! \brief Definition of touch phase configuration
 */
typedef struct
{
    uint32_t csio0Func: 3;      /*!< CSIO0 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio1Func: 3;      /*!< CSIO1 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio2Func: 3;      /*!< CSIO2 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio3Func: 3;      /*!< CSIO3 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio4Func: 3;      /*!< CSIO4 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio5Func: 3;      /*!< CSIO5 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio6Func: 3;      /*!< CSIO6 function, refer TouchDrv_CsioFuncType.*/
    uint32_t csio7Func: 3;      /*!< CSIO7 function, refer TouchDrv_CsioFuncType.*/
    uint32_t : 0;

    uint16_t freq: 4;           /*!< Sampling frequency, refer TouchDrv_FreqType.*/
    uint16_t num: 3;            /*!< Sampling number, refer TouchDrv_SampleNumType.*/
    uint16_t cf: 4;             /*!< Feedback capacitance, refer TouchDrv_CfType.*/
    uint16_t : 0;

    uint16_t rawFltCoef: 3;     /*!< Raw data filter coefficient, refer TouchDrv_FltCoefType.*/
    uint16_t baseFltPosCoef: 3; /*!< Base filter positive coefficient, refer TouchDrv_FltCoefType.*/
    uint16_t baseFltNegCoef: 3; /*!< Base filter negative coefficient, refer TouchDrv_FltCoefType.*/
    uint16_t : 0;

    uint32_t thrCoef: 8;        /*!< Touch threshold coefficient, the touch threshold = int(thrCoef^2/2) * thrFactor .*/
    uint32_t thrFactor: 3;      /*!< Touch threshold factor .*/
    uint32_t thrHyst: 2;        /*!< Touch threshold hysteresis coefficient, refer TouchDrv_HystCoefType.*/
    uint32_t touchDebNum: 2;    /*!< touch debouncer, refer TouchDrv_DebNumType.*/
    uint32_t noTouchDebNum: 2;  /*!< no-touch debouncer, refer TouchDrv_DebNumType.*/
    uint32_t : 0;

    uint16_t autoCaliPosCoef: 8; /*!< auto-calibration positive threshold coefficient, upper threshold = 16384 * autoCaliPosCoef .*/
    uint16_t autoCaliNegCoef: 8; /*!< auto-calibration negative threshold coefficient, lower threshold = 16384 * autoCaliPosCoef .*/

    uint16_t refCorEn: 1;       /*!< Reference correction enable .*/
    uint16_t refPhaseSel: 4;    /*!< Reference phase selection, refer TouchDrv_PhaseMaskType.*/
    uint16_t refCorCoef: 8;     /*!< Reference correction coefficient .*/
    uint16_t : 0;
} TouchDrv_PhaseCfgType;


/*! \brief Definition of touch driver configuration
 */
typedef struct
{
    const TouchDrv_PhaseCfgType *phaseCfg;  /*!< Phase configuration, refer TouchDrv_PhaseCfgType.*/
    uint16_t irqEn;                     /*!< Interrupt requst enable, refer TouchDrv_IrqEnType .*/
    uint8_t touchAndSel;                /*!< Touch phase selection when touch-and function enabled .*/
    uint8_t noTouchAndSel;              /*!< No-Touch phase selection when no-touch-and function enabled .*/
    uint16_t scanPeriod;                /*!< Scan period, range in [2ms, 4000ms] by 2ms step .*/
    TouchDrv_DozeMulType dozeMul;           /*!< Doze mode scan period multiple, refer TouchDrv_DozeMulType .*/
    uint8_t phaseEn;                    /*!< Phase enable .*/
    uint8_t autoDetecionEn;             /*!< Auto-Detection enable .*/
} TouchDrv_CfgType;

/*! \brief Definition of touch driver class
 */
typedef struct _TouchDrvType_
{
    void *null;             /*!< placeholder. */
} TouchDrvTypeType;

/*! \brief Definition of touch driver information
 */
typedef struct _TouchDrv_Info_
{
    uint8_t     irqState;  /*!< Touch interrupt state. */
    uint8_t     proxState; /*!< Phase state by Auot-Detecion . */
    int32_t     *raw;       /*!< Raw data. */
    int32_t     *base;      /*!< Basedata. */
    int32_t     *diff;      /*!< Diff data. */
} TouchDrv_InfoType;

/******************************************************************************
 * the globals
 ******************************************************************************/

/******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*! \brief Initializes the Touch driver module
 *
 * This function initializes Touch driver by setting the register
 * instance to it.
 *
 * \param[in] obj : pointer to Touch driver instance
 */
extern void TouchDrv_Init(TouchDrvTypeType *obj);

/*! \brief Configures the Touch module from a user configuration structure
 *
 * This function configures the Touch module from a user configuration structure
 *
 * \param[in] obj : pointer to Touch driver instance
 * \param[in] cfg : pointer to configuration structure
 */
extern void TouchDrv_Configure(TouchDrvTypeType *obj, TouchDrv_CfgType *cfg);

/*! \brief Calibration the Touch sensor
 *
 * This function calibarte the touch sensor
 *
 * \param[in] obj : pointer to Touch driver instance
 */
extern TouchDrv_StatusType TouchDrv_Calibration(TouchDrvTypeType *obj);

/*! \brief Start touch sampling and detection
 *
 * This function start touch module to sample capacitance and detect proxmity state
 *
 * \param[in] obj : pointer to Touch driver instance
 */
extern TouchDrv_StatusType TouchDrv_Start(TouchDrvTypeType *obj, TouchDrv_ModeType mode);

/*! \brief Stop touch sampling and detection
 *
 * This function stop touch module to sample capacitance and detect proxmity state
 *
 * \param[in] obj : pointer to Touch driver instance
 */
extern TouchDrv_StatusType TouchDrv_Stop(TouchDrvTypeType *obj);

/*! \brief Get touch raw data
 *
 * This function for getting touch raw data
 *
 * \param[in] obj      : pointer to Touch driver instance
 * \param[in] phStart : the start phase to be read
 * \param[in] len      : the len to be read
 * \param[out] data    : pointer to raw data buffer
 *
 */
extern TouchDrv_StatusType TouchDrv_GetRawdata(TouchDrvTypeType *obj, uint8_t phStart, uint8_t len, int32_t data[]);

/*! \brief Get touch base data
 *
 * This function for getting touch base data
 *
 * \param[in] obj      : pointer to Touch driver instance
 * \param[in] phStart : the start phase to be read
 * \param[in] len      : the len to be read
 * \param[out] data    : pointer to base data buffer
 *
 */
extern TouchDrv_StatusType TouchDrv_GetBasedata(TouchDrvTypeType *obj, uint8_t phStart, uint8_t len, int32_t data[]);

/*! \brief Get touch diff data
 *
 * This function for getting touch diff data
 *
 * \param[in] obj      : pointer to Touch driver instance
 * \param[in] phStart : the start phase to be read
 * \param[in] len      : the len to be read
 * \param[out] data    : pointer to diff data buffer
 *
 */
extern TouchDrv_StatusType TouchDrv_GetDiffdata(TouchDrvTypeType *obj, uint8_t phStart, uint8_t len, int32_t data[]);

/*! \brief Get touch cancel capacitance
 *
 * This function for getting touch cancel capacitance
 *
 * \param[in] obj      : pointer to Touch driver instance
 * \param[in] phStart : the start phase to be read
 * \param[in] len      : the len to be read
 * \param[out] data    : pointer to cancel data buffer
 *
 */
extern TouchDrv_StatusType TouchDrv_GetCancelCap(TouchDrvTypeType *obj, uint8_t phStart, uint8_t len, int32_t data[]);

/*! \brief Set touch cancel capacitance
 *
 * This function for setting touch cancel capacitance
 *
 * \param[in] obj      : pointer to Touch driver instance
 * \param[in] phStart : the start phase to be read
 * \param[in] len      : the len to be read
 * \param[out] data    : pointer to cancel data buffer
 *
 */
extern TouchDrv_StatusType TouchDrv_SetCancelCap(TouchDrvTypeType *obj, uint8_t phStart, uint8_t len, int32_t data[]);

/*! \brief Set touch module command
 *
 * This function for setting touch module command
 *
 * \param[in] obj : pointer to Touch driver instance
 * \param[in] cmd : touch fsm command
 *
 */
extern TouchDrv_StatusType TouchDrv_SetCmd(TouchDrvTypeType *obj, TouchDrv_HostCmdType cmd);

/*! \brief Get touch irq state
 *
 * This function for getting irq state
 *
 * \param[in] obj : pointer to Touch driver instance
 * \return touch irq state
 *
 */
extern uint16_t TouchDrv_GetIrqState(TouchDrvTypeType *obj);

/*! \brief Get touch proxmity state
 *
 * This function for getting proxmity state
 *
 * \param[in] obj : pointer to Touch driver instance
 * \return touch proxmity state
 *
 */
extern uint8_t TouchDrv_GetProxState(TouchDrvTypeType *obj);

/*! \brief Get touch fsm state
 *
 * This function for getting fsm state
 *
 * \param[in] obj : pointer to Touch driver instance
 * \return touch fsm state
 *
 */
extern uint8_t TouchDrv_GetDebugState(TouchDrvTypeType *obj);

/*! \brief Clear touch irq state
 *
 * This function for clearing touch irq state
 *
 * \param[in] obj : pointer to Touch driver instance
 *
 */
extern void TouchDrv_CleanIrqState(TouchDrvTypeType *obj);

/*! \brief Register touch module io interface
 *
 * This function for registering touch module io interface
 *
 * \param[in] prt : pointer to touch io interface
 *
 */
extern void TouchDrv_RegisterInterfaceFun(TouchDrv_IfHubType *prt);

/*! \brief touch module delay
 *
 * This function block to delay with given parameters
 *
 * \param[in] delay : delay time in milliseconds
 */
extern int8_t TouchDrv_UtilDelay(uint32_t Delay);

/*! \brief touch module register write access function
 *
 * This function write touch module register by byte buffer
 *
 * \param[in] addr : touch module register
 * \param[in] buff : pointer to the value that will be write to touch module
 * \param[in] size : write length in byte
 */
extern int8_t TouchDrv_UtilWriteReg(uint16_t addr, uint8_t *buff, uint32_t size);

/*! \brief touch module register write access function
 *
 * This function write touch module register by byte buffer
 *
 * \param[in] addr  : touch module register
 * \param[out] buff : pointer to the value that read out from touch module
 * \param[in] size  : read length in byte
 */
extern int8_t TouchDrv_UtilReadReg(uint16_t addr, uint8_t *buff, uint32_t size);

/*! \brief Polling touch module irq state
 *
 * This function poll touch module irq state
 *  \return 0 means no touch irq, 1 means touch irq happend
 *
 */
extern uint8_t TouchDrv_UtilPollingIrq(void);

/*! \brief touch module register write access function
 *
 * This function write touch module register by double-word
 *
 * \param[in] addr  : touch module register
 * \param[in] value : the value that will be write to touch module
 */
extern int8_t TouchDrv_UtilWriteRegDword(uint16_t addr, uint32_t value);

/*! \brief touch module register write access function
 *
 * This function write touch module register by double-word
 *
 * \param[in] addr  : touch module register
 * \param[in] value : pointer to the value that read out from touch module
 */
extern int8_t TouchDrv_UtilReadRegDword(uint16_t addr, uint32_t *value);

/*! \brief touch module communication
 *
 * This function write touch communication package to uart tx fifo
 *
 * \param[in] packet : ponter to the package that will be send
 * \param[in] len    : package len in byte
 */
extern int8_t TouchDrv_UtilTx(uint8_t *packet, uint16_t len);

/*! \brief update touch scan period
 *
 * This function update touch scan period
 *
 * \param[in] obj        : pointer to Touch driver instance
 * \param[in] scanPeriod : scan period in millisecond
 * \param[in] doze_mul   : auto-detection doze mode scan period multiple
 */
extern void TouchDrv_UpdateScanPeriod(TouchDrvTypeType *obj, uint16_t scanPeriod, TouchDrv_DozeMulType doze_mul);

/*! \brief update touch interrupt request
 *
 * This function update touch interrupt request
 *
 * \param[in] obj           : pointer to Touch driver instance
 * \param[in] irqEn         : interrupt request enable, refer TouchDrv_IrqEnType
 * \param[in] touchAndSel   : touch phase selection when touch-and function enabled
 * \param[in] noTouchAndSel : no-touch phase selection when no-touch-and function enabled
 */
extern void TouchDrv_UpdateIrqCfg(TouchDrvTypeType *obj, TouchDrv_IrqEnType irqEn, uint8_t touchAndSel, uint8_t noTouchAndSel);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif
