/* 权威毫秒时间 —— 唯一入口 time_now_ms()。
 *
 * 两个后端各自实现，上层（CAN / Runtime / 诊断）只依赖这一个入口：
 *   裸机   —— SysTick ISR 经 time_tick() 累加
 *   RTOS   —— 直接取内核 tick 换算，不重复维护计数器
 *
 * 已知限制：裸机下中断被长时间屏蔽或 CPU 进 STOP 期间不累加，elapsed 会偏小。
 * 需要"关中断也不丢时间"的场景（Flash 擦写超时、休眠时长测量）不能依赖
 * 本模块的毫秒快照。RTOS 后端同理受内核 tick 精度约束。 */

#ifndef CORE_TIME_H
#define CORE_TIME_H

#include <stdint.h>

/** 毫秒时间戳。所有公共毫秒接口统一使用本类型。 */
typedef uint32_t time_ms_t;

/** 允许的期限跨度上限。比较时按无符号模运算，不可跨越完整回绕。 */
#define TIME_MAX_SPAN_MS (UINT32_MAX / 2U)

/** @brief 推进毫秒计数
 *  @param period_ms 本次节拍间隔(ms)
 *  @note  只能由 SysTick ISR 调用。RTOS 构建由内核 tick 提供，不调用此函数，
 *         但保留声明以免条件编译扩散到调用点。 */
void time_tick(uint32_t period_ms);

/** @brief 读毫秒快照
 *  @return 自启动起的毫秒数，约 49.71 天回绕 */
time_ms_t time_now_ms(void);

#endif /* CORE_TIME_H */
