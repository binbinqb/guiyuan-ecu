#include "autoconfig.h"
#include "board.h"
#include "hal_can.h"
#include "hal_can_cmd.h"
#include "hal_sh.h"
#include "hal_wdg.h"
#include "periodic.h"
#include "runtime.h"

enum {
    STARTUP_BOARD_FAILED = 1,
    STARTUP_RUNTIME_FAILED,
};

/* 由 cmd_sys 通过 sys 命令读取，跨文件可见。 */
volatile uint32_t startup_error;
volatile uint32_t missed_periods;

static void run_once(uint32_t now_ms)
{
    static uint32_t last_ms;
    static uint32_t last_missed;
    uint32_t periods;

    /* Shell 与 CAN 收帧每轮都推进，不随心跳周期。 */
    hal_sh_task();
    hal_can_poll_all();

    periods = periodic_take(now_ms, CONFIG_HEARTBEAT_MS, &last_ms);
    if (periods != 0U) {
        missed_periods += periods - 1U;
        board_toggle_led();
    }

#if defined(CONFIG_WDG)
    /* 只有本轮没有新增漏周期才刷新：漏周期意味着实时性已经破坏，
     * 此时继续喂狗等于掩盖故障。 */
    if (missed_periods == last_missed) {
        (void)hal_wdg_refresh();
    }
    last_missed = missed_periods;
#endif
}

int main(void)
{
    if (board_init()) {
        (void)hal_can_cmd_attach();
        hal_sh_banner();
        runtime_run(run_once);
        startup_error = STARTUP_RUNTIME_FAILED;
    } else {
        startup_error = STARTUP_BOARD_FAILED;
    }

    for (;;) {
    }
}
