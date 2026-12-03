/* 低功耗模式 —— 仅 STOP。
 *
 * 能力依据：用户手册 V2.5 §33.4 表 33-1/33-2，推导见 docs/power-capability-matrix.md。
 *
 * 为什么不做 STANDBY：该模式下仅 LPO 运行，WDG 不是唤醒源且手册明确不建议
 * 在此工作，进入即放弃看门狗保护；同时 CMU 与 FCCU 全关，频率超限与故障
 * 汇聚无人监视。这三点与"不得为了进入休眠偷偷关闭安全监督"直接冲突，
 * 属整车级取舍，本项目不采用。
 *
 * STOP 的性质：电源与 LPO 保持，CPU 停止，WDG 继续可用，同步中断唤醒。 */

#ifndef HAL_POWER_H
#define HAL_POWER_H

#include "hal_comm.h"
#include "hal_gpio.h"

/** 电源模式。 */
typedef enum {
    HAL_POWER_MODE_RUN = 0,  /**< 正常运行 */
    HAL_POWER_MODE_STOP      /**< CPU 停止，电源与 LPO 保持，同步唤醒 */
} hal_power_mode_t;

/** 唤醒条件。至少选择一个已经支持的唤醒源。 */
typedef struct {
    hal_gpio_handle_t wake_pin; /**< 已使能 IRQ 的物理数字输入，NULL 禁用 */
    bool wake_on_can0;  /**< CAN0 PNET，配合 LPIT 超时使用 */
    uint16_t can0_std_id; /**< 标准数据帧完整 ID */
    uint32_t lpit_timeout_ms; /**< LPIT 单次唤醒，0 禁用，最大 10000 ms */
    bool (*event_pending)(void); /**< 本轮唤醒事件已由 ISR 锁存；关中断调用，不得阻塞 */
} hal_power_wake_t;

/** @brief 绑定 PMC/ACG 并初始化
 *  @retval HAL_OK 成功 */
hal_status_t hal_power_init(void);

/** @brief 进入 STOP 模式，返回时已完成唤醒
 *  @param wake 唤醒条件；管脚唤醒要求提供 event_pending
 *  @retval HAL_OK PMC 确认 STOP，运行时钟和时基已恢复
 *  @retval HAL_ERR_BUSY 本轮事件提前到达或 WFI 未进入 STOP
 *  @note  裸机线程上下文调用；打开唤醒 IRQ 前清零本轮锁存。
 *         时钟或时基恢复失败返回错误；频率未知时保持节拍屏蔽。
 *  @retval HAL_ERR_PARAM 未指定任何唤醒源
 *  @retval HAL_ERR_NOT_INIT 未初始化
 *  @note  调用前后需由上层保证无 Flash 操作在途（见 docs/flash-constraints.md）。 */
hal_status_t hal_power_enter_stop(const hal_power_wake_t *wake);

/** @brief 读本次启动是否来自休眠唤醒
 *  @return RUN 表示正常上电；STOP 表示由 STOP 唤醒 */
hal_power_mode_t hal_power_last_wake_mode(void);

/** @brief 读最近一次 STOP 唤醒的来源
 *  @return 唤醒源名称，未知返回 "unknown"
 *  @note  enter_stop 在清除硬件标志**之前**保存该值，否则上层无法区分
 *          是管脚、定时器还是复位脚唤醒的。 */
const char *hal_power_last_wake_source_str(void);

/** @brief 最近一次 STOP 挂起的 GPIO，未检测到时返回 NULL。 */
hal_gpio_handle_t hal_power_last_wake_pin(void);

#endif /* HAL_POWER_H */
