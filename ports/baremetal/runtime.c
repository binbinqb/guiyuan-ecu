#include "autoconfig.h"
#include "runtime.h"
#include "hal_cpu.h"
#include "core_time.h"

/* 时基由 board_init() 建立，本循环是时间快照的唯一写入上下文。 */
void runtime_run(runtime_step_fn step)
{
    for (;;) {
        time_update();
        step(time_now_ms());
#if defined(CONFIG_BAREMETAL_IDLE_WFI)
        cpu_wait_for_interrupt();
#endif
    }
}
