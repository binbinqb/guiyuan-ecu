/* 硬件看门狗。
 *
 * 边界（文档 11.2）：本模块只执行配置与刷新序列。"什么时候该喂"由上层
 * 健康判定决定——不在 SysTick ISR 或空闲循环里无条件刷新。刷新点必须是
 * 一个明确的健康证据（本轮调度无遗漏、关键模块未报错），而不是"还能跑"。
 *
 * 已运行且被锁定的看门狗不允许被静默关闭。EVB 允许在显式配置下关闭，
 * 正式产品应由 WDG 配置与监督策略决定。 */

#ifndef HAL_WDG_H
#define HAL_WDG_H

#include "hal_comm.h"

/** 看门狗运行状态快照。 */
typedef struct {
    bool     enabled;         /**< 计数器是否正在运行 */
    bool     update_allowed;  /**< 配置是否仍可修改(未被锁定) */
    bool     window_enabled;  /**< 是否启用窗口模式 */
    uint32_t timeout_ms;      /**< 当前超时时间(ms) */
    uint32_t window_ms;       /**< 当前窗口下限(ms)，0 表示未启用 */
} hal_wdg_status_t;

/** @brief 按板级 cfg_wdg 配置并启动看门狗
 *  @retval HAL_OK 已启动
 *  @retval HAL_ERR_HARDWARE 时钟或配置不可用
 *  @note  幂等：已启动时只按新配置刷新超时值。
 *         启动后不应再被无条件关闭。 */
hal_status_t hal_wdg_init(void);

/** @brief 启动计数器(已在运行时为空操作)
 *  @retval HAL_OK 运行中；@ref HAL_ERR_NOT_INIT 未初始化 */
hal_status_t hal_wdg_start(void);

/** @brief 刷新计数器
 *  @retval HAL_OK 已刷新
 *  @retval HAL_ERR_NOT_READY 计数器未运行或已锁死
 *  @retval HAL_ERR_HARDWARE 处于窗口禁区(过早刷新)，本次刷新无效
 *  @note  调用点必须代表健康证据，不要在中断或空转循环里调用。 */
hal_status_t hal_wdg_refresh(void);

/** @brief 读当前状态
 *  @param status 输出，不得为 NULL
 *  @retval HAL_OK / @ref HAL_ERR_PARAM */
hal_status_t hal_wdg_get_status(hal_wdg_status_t *status);

/** @brief 是否已启用(供上层决定是否承担刷新责任) */
bool hal_wdg_is_enabled(void);

/** @brief 关闭看门狗
 *  @retval HAL_OK 已关闭; @ref HAL_ERR_NOT_INIT 未初始化
 *  @warning 这是**显式放弃安全监督**，不是常规操作。仅用于硬件本身要求
 *           关闭的场合（如进入 STANDBY——手册注明该模式下 WDG 非唤醒源、
 *           继续运行会产生非预期结果）。已锁定的看门狗可能拒绝关闭，
 *           此时返回 @ref HAL_ERR_HARDWARE，调用方必须重新评估休眠决策。 */
hal_status_t hal_wdg_disable(void);

#endif /* HAL_WDG_H */
