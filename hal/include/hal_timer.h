/* 专用自由运行计数资源接口。
 *
 * 这个计数器是系统唯一的权威时基：递增、无副作用、ISR 可读。
 * 它和调度节拍（SysTick / RTOS tick）是两回事——关中断、丢 tick 都不能让
 * elapsed 时间变短。
 *
 * 使用约束：
 *   - 初始化失败时不得让 Core Time 继续使用；
 *   - 位宽 W、频率 F 决定回绕时间 2^W/F，Core Time 两次更新间隔必须
 *     严格小于该值并留足余量；
 *   - PWM/ADC 触发等不得占用本资源。 */

#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#include "hal_comm.h"

/** 自由运行计数器的实际能力，由平台在初始化后填写。 */
typedef struct {
    uint32_t freq_hz;      /**< 计数频率（实际配置计算值，不要求恰好 1 MHz） */
    uint8_t  counter_bits; /**< 计数位宽，决定回绕周期 2^bits/freq_hz */
} hal_timer_counter_info_t;

/** @brief 绑定并启动板级配置的专用计数通道
 *  @retval HAL_OK 就绪；@ref HAL_ERR_HARDWARE 时钟或通道配置失败 */
hal_status_t hal_timer_timebase_init(void);

/** @brief 查询计数器能力
 *  @param info 输出，不得为 NULL
 *  @retval HAL_OK / @ref HAL_ERR_PARAM（未初始化或指针为空） */
hal_status_t hal_timer_timebase_get_info(hal_timer_counter_info_t *info);

/** @brief 读原始计数
 *  @return 单调递增计数，硬件递减则已归一化；未初始化时返回 0
 *  @note  无清标志、停计数等副作用，可在 ISR 中调用。 */
uint32_t hal_timer_timebase_raw(void);

#endif /* HAL_TIMER_H */
