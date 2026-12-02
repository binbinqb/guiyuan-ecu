#include "runtime.h"
#include "hal/monotonic.h"
#include "wake_tick.h"

void runtime_run(runtime_step_fn step)
{
    if (!wake_tick_start()) {
        return;
    }

    for (;;) {
        step(time_now_ms());
        wait_for_irq();
    }
}
