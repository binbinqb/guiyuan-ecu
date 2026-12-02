#include "autoconfig.h"
#include "board.h"
#include "periodic.h"
#include "runtime.h"

enum {
    STARTUP_BOARD_FAILED = 1,
    STARTUP_RUNTIME_FAILED,
};

static volatile uint32_t startup_error;
static volatile uint32_t missed_periods;

static void run_once(uint32_t now_ms)
{
    static uint32_t last_ms;
    uint32_t periods = periodic_take(now_ms, CONFIG_HEARTBEAT_MS, &last_ms);

    if (periods != 0U) {
        missed_periods += periods - 1U;
        board_toggle_led();
    }
}

int main(void)
{
    if (board_init()) {
        runtime_run(run_once);
        startup_error = STARTUP_RUNTIME_FAILED;
    } else {
        startup_error = STARTUP_BOARD_FAILED;
    }

    for (;;) {
    }
}
