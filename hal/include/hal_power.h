/* 低功耗模式。
 *
 * 能力依据：用户手册 V2.5 §33.4 表 33-1/33-2，推导见 docs/power-capability-matrix.md。
 *
 * 两个模式的本质差别必须体现在接口上：
 *   - STOP：电源与 LPO 保持，WDG 可用且其超时中断可唤醒，休眠期间仍受监督。
 *   - STANDBY：仅 LPO 运行，WDG 不是唤醒源（手册明确不建议在此模式工作），
 *              进入即放弃看门狗保护。因此本接口**强制**调用方显式声明接受，
 *              避免"顺手进待机"把安全监督丢掉。 */

#ifndef HAL_POWER_H
#define HAL_POWER_H

#include "hal_comm.h"

/** 电源模式。 */
typedef enum {
    HAL_POWER_MODE_RUN = 0,  /**< 正常运行 */
    HAL_POWER_MODE_STOP,     /**< CPU 停止，电源与 LPO 保持，同步唤醒 */
    HAL_POWER_MODE_STANDBY   /**< 仅 LPO，SRAM 保持但不可访问，异步唤醒 */
} hal_power_mode_t;

/** 唤醒条件。全部为 false 时不允许进入休眠——没有唤醒源就等于挂死。 */
typedef struct {
    bool wake_on_pin;   /**< 管脚中断唤醒(需相应端口已配置中断) */
    bool wake_on_can0;  /**< CAN0 唤醒(STOP 有效，需总线 PNET 配置) */
    bool wake_on_lpit;  /**< LPIT 超时唤醒(需已配置周期中断) */
} hal_power_wake_t;

/** @brief 绑定 PMC/ACG 并初始化
 *  @retval HAL_OK 成功 */
hal_status_t hal_power_init(void);

/** @brief 进入 STOP 模式，返回时已完成唤醒
 *  @param wake 唤醒条件，不得全为 false
 *  @retval HAL_OK 已唤醒
 *  @retval HAL_ERR_PARAM 未指定任何唤醒源
 *  @retval HAL_ERR_NOT_READY 看门狗剩余时间不足以覆盖本次休眠
 *  @note  调用前后需由上层保证无 Flash 操作在途。 */
hal_status_t hal_power_enter_stop(const hal_power_wake_t *wake);

/** @brief 进入 STANDBY 模式
 *  @param wake 唤醒条件
 *  @param accept_no_supervision 必须为 true，否则直接拒绝
 *  @retval HAL_OK 已进入(通常伴随复位唤醒，不返回)
 *  @retval HAL_ERR_PARAM 未指定唤醒源，或未显式接受"期间无看门狗监督"
 *  @warning 本模式手册明确不建议运行 WDG。进入前会关闭看门狗，
 *           唤醒后由复位重建，期间发生挂死无人兜底。 */
hal_status_t hal_power_enter_standby(const hal_power_wake_t *wake,
                                     bool accept_no_supervision);

/** @brief 读本次启动是否来自休眠唤醒
 *  @return RUN 表示正常上电；STOP/STANDBY 表示由此模式唤醒 */
hal_power_mode_t hal_power_last_wake_mode(void);

#endif /* HAL_POWER_H */
