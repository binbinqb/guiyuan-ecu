#include "wake_tick.h"
#include "soc.h"
#include "drivers/cpu/cva/CVM014x.h"

void SysTick_Handler(void)
{
    /* The bare-metal tick wakes WFI. LPIT supplies elapsed time. */
}

bool wake_tick_start(void)
{
    return SysTick_Config(CORE_CLOCK_HZ / 1000U) == 0U;
}

void wait_for_irq(void)
{
    __WFI();
}
