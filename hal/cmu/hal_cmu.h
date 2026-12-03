/**
 * @file    hal_cmu.h
 * @brief   CMU 时钟监测单元公共接口（平台无关）
 *
 * @details 设计说明（遵循 00-编码规则）：
 *          - 本头文件零 SDK 依赖，只定义平台无关的 CMU 抽象;
 *          - 换 MCU 只改 hal_cmu_<mcu>.c，接口不变;
 *          - 结构体逐字段中文注释，方便生成文档;
 *          - 门控时钟使能与频率查询复用 hal_clock（时钟所有权在 hal_clock）。
 *
 *          CMU 原理（以 CVM014x 为例）：
 *          PLL / FIRC / SOSC 三个被监测时钟，以 SIRC 为参考钟计数比对，
 *          偏差超 ±允许范围 时触发「中断」或「复位」。多用于安全监测：
 *          系统 PLL 一旦漂移，尽早发现并上报/兜底，避免带病运行。
 *
 *          状态码遵循 hal_comm 规范：可失败接口统一返回 @ref hal_status_t,
 *          查询数据（故障方向标志）经 out 参数带出。
 *
 * 用法示例：
 * @code
 *   hal_cmu_init();                                 // 按 cfg_cmu 表启动各通道
 *   hal_cmu_is_fault(HAL_CMU_CH_PLL, &hi, &lo, &f); // 轮询查故障
 *   hal_cmu_clear(HAL_CMU_CH_PLL);                  // 故障处理完，清标志
 * @endcode
 *
 * @note    遵守 MISRA C:2012 Required 规则。
 */

#ifndef HAL_CMU_H
#define HAL_CMU_H

#include "hal_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================
 * 被监测的时钟通道
 * ================================================================ */
typedef enum {
    HAL_CMU_CH_PLL  = 0,   /**< 监测 PLL 时钟（SDK 通道 CMUP） */
    HAL_CMU_CH_FIRC = 1,   /**< 监测 FIRC 时钟（SDK 通道 CMUF） */
    HAL_CMU_CH_SOSC = 2,   /**< 监测外部晶振/振荡器时钟（SDK 通道 CMUS） */

    HAL_CMU_CH_NUM         /**< 通道数量 */
} hal_cmu_ch_t;

/* ================================================================
 * 超限动作
 * ================================================================ */
typedef enum {
    HAL_CMU_EVENT_OFF   = 0,  /**< 只测不动作，上层轮询读故障标志 */
    HAL_CMU_EVENT_INT   = 1,  /**< 超限 → 触发 CMU 中断 */
    HAL_CMU_EVENT_RESET = 2   /**< 超限 → MCU 复位（无中断） */
} hal_cmu_event_t;

/* ================================================================
 * 超限回调（可选）
 * ================================================================ */

/**
 * @brief  超限回调原型
 * @param ch   触发故障的通道
 * @param high true=频率偏高, false=频率偏低
 * @note   触发于中断上下文，应尽量短小（只置标志/发事件，不做耗时操作）。
 */
typedef void (*hal_cmu_cb_t)(hal_cmu_ch_t ch, bool high);

/* ================================================================
 * 配置表项（cfg_cmu.c 定义，纯数据零逻辑）
 * 门限 highRefFreq/lowRefFreq 由适配层按 dev_pct 自动计算，
 * 用户无需手填，保证表只放意图不清边界值。
 * ================================================================ */
typedef struct {
    hal_cmu_ch_t    ch;       /**< 被监测的时钟通道 */
    bool            enable;   /**< 是否使能本通道监测 */
    uint32_t        ref_cnt;  /**< 参考钟计数窗口（默认 5000；越大越准但响应越慢） */
    uint32_t        dev_pct;  /**< 允许偏差百分比 1~50，门限按 ±dev_pct% 自动算 */
    hal_cmu_event_t event;    /**< 超限动作：OFF / INT / RESET */
    hal_cmu_cb_t    cb;       /**< 超限回调（可 NULL；仅 event=INT 时有效） */
} hal_cmu_cfg_item_t;

/* ================================================================
 * API（由 hal_cmu_<mcu>.c 实现）
 * ================================================================ */

/**
 * @brief  初始化并启动 CMU 监测（按 cfg_cmu 表配置各通道）
 * @return @ref hal_status_t
 * @retval HAL_OK           全部使能通道配置成功
 * @retval HAL_ERR_PARAM    cfg 表项参数非法（dev_pct 越界）
 * @retval HAL_ERR_HARDWARE 通道模块时钟使能/频率查询失败
 * @note   任一使能通道配置失败即返回，上层按安全策略决定是否停车。
 */
hal_status_t hal_cmu_init(void);

/**
 * @brief  单独启动某通道监测（若 init 时该通道未使能，可后续补启）
 * @param[in] ch 目标通道
 * @return @ref hal_status_t
 * @retval HAL_OK           成功（含已运行时的幂等返回）
 * @retval HAL_ERR_PARAM    通道号越界
 * @retval HAL_ERR_NOT_INIT 该通道未经 init 配置
 */
hal_status_t hal_cmu_start(hal_cmu_ch_t ch);

/**
 * @brief  停止某通道监测
 * @param[in] ch 目标通道
 * @return @ref hal_status_t
 * @retval HAL_OK           成功（含已停止时的幂等返回）
 * @retval HAL_ERR_PARAM    通道号越界
 * @retval HAL_ERR_NOT_INIT 该通道未经 init 配置
 */
hal_status_t hal_cmu_stop(hal_cmu_ch_t ch);

/**
 * @brief  读取某通道是否发生超限故障
 * @param[in]  ch    目标通道
 * @param[out] high  输出：频率偏高标志（可为 NULL）
 * @param[out] low   输出：频率偏低标志（可为 NULL）
 * @param[out] fault 输出：综合故障标志 = high 或 low（可为 NULL）
 * @return @ref hal_status_t
 * @retval HAL_OK        成功（无故障也返回 HAL_OK，看 fault 取值）
 * @retval HAL_ERR_PARAM 通道号越界
 * @note   故障标志由 ISR 锁存，本接口只读不清除；
 *         处理完毕后调用 hal_cmu_clear() 清标志。
 */
hal_status_t hal_cmu_is_fault(hal_cmu_ch_t ch, bool *high, bool *low, bool *fault);

/**
 * @brief  清除某通道故障标志（故障处理完毕后调用）
 * @param[in] ch 目标通道
 * @return @ref hal_status_t
 * @retval HAL_OK           成功
 * @retval HAL_ERR_PARAM    通道号越界
 * @retval HAL_ERR_NOT_INIT 该通道未经 init 配置
 * @note   重新启动监测使用 hal_cmu_start()。
 */
hal_status_t hal_cmu_clear(hal_cmu_ch_t ch);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CMU_H */
