#include "core_time.h"
#include "autoconfig.h"

#if defined(CONFIG_FREERTOS)

#include "FreeRTOS.h"
#include "task.h"

/* 内核已维护 tick，这里只做换算，不再累加第二份计数。
 * portTICK_PERIOD_MS 由 configTICK_RATE_HZ 决定，保证 tick 非 1000 Hz 时
 * 返回的仍是真实毫秒。 */
time_ms_t time_now_ms(void)
{
    return (time_ms_t)((uint32_t)xTaskGetTickCount() * (uint32_t)portTICK_PERIOD_MS);
}

void time_tick(uint32_t period_ms)
{
    (void)period_ms;   /* RTOS 下由内核 tick 推进，此接口不使用 */
}

#else

/* 唯一写入者：SysTick ISR。 */
static volatile time_ms_t now_ms;

void time_tick(uint32_t period_ms)
{
    now_ms += period_ms;
}

time_ms_t time_now_ms(void)
{
    return now_ms;
}

#endif
