/**
 * @file    hal_systick.h
 * @brief   SysTick 时基 HAL — 接口定义（平台无关）
 *
 * @details 提供三件事:
 *            - 提供调度节拍及兼容毫秒接口（@ref hal_systick_ms / @ref hal_systick_elapsed）;
 *            - 阻塞式毫秒延时（仅供 bring-up 与短硬件建立延时）;
 *            - 阻塞式微秒延时（裸机读取 SysTick 当前计数，RTOS 使用 DWT, 与时基独立）。
 *
 * @warning @ref hal_systick_delay_ms 与 @ref hal_systick_delay_us 均为阻塞实现,
 *          只允许在启动期或缺省任务中使用; 应用层周期性逻辑一律走
 *          @ref hal_systick_elapsed 做非阻塞判时。
 *
 * @note    裸机毫秒数由 SysTick ISR 累加, 32 位回绕安全 —— 与 @ref hal_systick_elapsed
 *          配合使用时, 回绕由无符号减法自然处理。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 */

#ifndef HAL_SYSTICK_H
#define HAL_SYSTICK_H

#include "hal_comm.h"

/**
 * @brief 配置周期性 SysTick 中断
 * @param[in] core_clock_hz 内核时钟频率(Hz), 用于计算重装载值
 * @param[in] period_ms     中断周期(ms); 1ms 软件时基应传 1
 * @return 执行结果
 * @retval 0  成功
 * @retval -1 @p core_clock_hz 或 @p period_ms 为 0(除零保护)
 * @note   应在启动期调用一次。
 */
int hal_systick_init(uint32_t core_clock_hz, uint32_t period_ms);

/**
 * @brief 读单调递增的本地时间
 * @return 自 @ref hal_systick_init 起的毫秒数(32 位回绕)
 * @note   与 @ref hal_systick_elapsed 配合使用时, uint32_t 回绕安全。
 */
uint32_t hal_systick_ms(void);

/**
 * @brief 判断自 start_ms 起是否已超时(非阻塞)
 * @param[in] start_ms   起始时刻(取自 @ref hal_systick_ms)
 * @param[in] timeout_ms 超时门限(ms)
 * @retval true  已到达/超过门限
 * @retval false 尚未到达
 */
bool hal_systick_elapsed(uint32_t start_ms, uint32_t timeout_ms);

/**
 * @brief 毫秒级阻塞延时
 * @param[in] delay_ms 延时长度(ms)
 * @warning 阻塞实现 —— 只用于 bring-up 或短硬件建立延时, 勿放入高频路径。
 */
void hal_systick_delay_ms(uint32_t delay_ms);

/**
 * @brief 微秒级阻塞延时
 * @param[in] delay_us 延时长度(µs)
 * @details 用于短硬件建立延时(如 HSD 故障复位脉冲 ≥10µs)。裸机读取 SysTick 当前计数，RTOS 使用 DWT,
 *          随内核时钟递增, 与时基无关; 未初始化(s_core_hz == 0)时直接返回,
 *          不会空转或死循环。
 */
void hal_systick_delay_us(uint32_t delay_us);

#endif /* HAL_SYSTICK_H */
