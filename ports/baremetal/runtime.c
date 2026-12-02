#include "autoconfig.h"
#include "runtime.h"
#include "hal_cpu.h"
#include "hal_systick.h"

/* 时基由 board_init() 通过 hal_systick_init() 建立，本函数不会提前返回。 */
void runtime_run(runtime_step_fn step)
{
    for (;;) {
        step(hal_systick_ms());
#if defined(CONFIG_BAREMETAL_IDLE_WFI)
        cpu_wait_for_interrupt();
#endif
    }
}
