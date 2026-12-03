/* 权威毫秒时间 —— 裸机唯一时基：SysTick。
 *
 * 全系统只有一个时间基准：SysTick 中断累加。不再维护第二套硬件自由运行
 * 计数。代价要说清：中断被长时间屏蔽或 CPU 进入 STOP 期间不会累加，
 * elapsed 会偏小。需要"关中断也不丢时间"的场景（Flash 擦写超时、
 * 休眠时长测量）不能依赖本模块的毫秒快照，须另找硬件计数。
 *
 * 写入上下文唯一：SysTick ISR。读取可来自任意上下文。 */

#ifndef CORE_TIME_H
#define CORE_TIME_H

#include <stdint.h>

/** 毫秒时间戳。所有公共毫秒接口统一使用本类型。 */
typedef uint32_t time_ms_t;

/** 允许的期限跨度上限。比较时按无符号模运算，不可跨越完整回绕。 */
#define TIME_MAX_SPAN_MS (UINT32_MAX / 2U)

/** @brief 推进毫秒计数
 *  @param period_ms 本次节拍间隔(ms)
 *  @note  只能由 SysTick ISR 调用。其他上下文调用会破坏单调性。 */
void time_tick(uint32_t period_ms);

/** @brief 读毫秒快照
 *  @return 自启动起的毫秒数，约 49.71 天回绕 */
time_ms_t time_now_ms(void);

#endif /* CORE_TIME_H */
