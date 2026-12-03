/* 权威毫秒时间。
 *
 * 数据来源是 HAL Timer 的自由运行计数，不是 SysTick 中断累加：
 * 调度节拍丢了、中断被长时间屏蔽，elapsed 时间都不能变短。
 *
 * 换算用无符号模差处理回绕，余数跨次累积，避免低频计数丢精度。
 * 写入只有一个上下文（Runtime 每轮的 time_update），读取可来自 ISR。 */

#ifndef CORE_TIME_H
#define CORE_TIME_H

#include "hal_comm.h"

/** 毫秒时间戳。所有公共毫秒接口统一使用本类型。 */
typedef uint32_t time_ms_t;

/** 允许的期限跨度上限。比较时按无符号模运算，不可跨越完整回绕。 */
#define TIME_MAX_SPAN_MS (UINT32_MAX / 2U)

/** @brief 建立时间锚点
 *  @retval HAL_OK 就绪；@ref HAL_ERR_HARDWARE 时基未初始化或频率无效
 *  @note  必须在 hal_timer_timebase_init() 之后调用。 */
hal_status_t time_init(void);

/** @brief 采样一次原始计数并推进毫秒快照
 *  @note  唯一写入上下文，由 Runtime 每轮调用。两次调用间隔必须远小于
 *         计数器的完整回绕周期。 */
void time_update(void);

/** @brief 读已发布的一致的毫秒快照
 *  @return 自 time_init 起的毫秒数，约 49.71 天回绕 */
time_ms_t time_now_ms(void);

/** @brief 把原始计数增量折算成毫秒，余数跨次累积
 *  @param delta_raw 本次与上次采样的差值（无符号模差，已处理回绕）
 *  @param freq_hz   计数频率，不得为 0
 *  @param remainder 余数累积器，跨次调用保留，不得为 NULL
 *  @return 本次应增加的毫秒数（可能为 0）
 *  @note  抽成纯函数是为了脱离硬件做单元测试。 */
uint32_t time_raw_to_ms(uint32_t delta_raw, uint32_t freq_hz, uint32_t *remainder);

#endif /* CORE_TIME_H */
