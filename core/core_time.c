#include "core_time.h"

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
