#include "core_time.h"

/* One writer: the bare-metal SysTick ISR, or the simulated tick on Host. */
static volatile time_ms_t milliseconds;

void time_tick(uint32_t period_ms)
{
    milliseconds += period_ms;
}

time_ms_t time_now_ms(void)
{
    return milliseconds;
}
