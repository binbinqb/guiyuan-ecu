/* 项目级系统命令：报告启动错误、漏周期、时基运行时长与关键时钟。
 * 这些状态只在本工程有意义，因此放在 project 下，不进 hal。 */

#include "autoconfig.h"
#include "hal_clock.h"
#if defined(CONFIG_BAREMETAL)
#include "hal_reset.h"
#endif
#include "hal_sh.h"
#include "hal_systick.h"

/* 由 main.c 维护。 */
extern volatile uint32_t startup_error;
extern volatile uint32_t missed_periods;

static int cmd_sys(int argc, char *argv[])
{
    uint32_t core_hz = 0U;
    uint32_t apb_hz = 0U;

    (void)argv;

    if (argc == 2 && argv[1][0] == 't') {
        hal_sh_print("uptime = %u ms\r\n", (unsigned)hal_systick_ms());
        return 0;
    }
    if (argc >= 2) {
        hal_sh_print("usage: sys [t]\r\n");
        return 0;
    }

#if defined(CONFIG_BAREMETAL)
    hal_sh_print("timebase  = SysTick 1 ms\r\n");
    hal_sh_print("reset     = %s\r\n", hal_reset_cause_str(hal_reset_get_cause()));
#endif
    (void)hal_clock_get_freq(HAL_CLOCK_CORE, &core_hz);
    (void)hal_clock_get_freq(HAL_CLOCK_APB, &apb_hz);

    hal_sh_print("uptime    = %u ms\r\n", (unsigned)hal_systick_ms());
    hal_sh_print("core/apb  = %u / %u Hz\r\n", (unsigned)core_hz, (unsigned)apb_hz);
    hal_sh_print("heartbeat = %u ms\r\n", (unsigned)CONFIG_HEARTBEAT_MS);
    hal_sh_print("missed    = %u\r\n", (unsigned)missed_periods);
    hal_sh_print("start_err = %u\r\n", (unsigned)startup_error);
    return 0;
}

HAL_SH_EXPORT_CMD(sys, cmd_sys, "sys -- runtime time base and clock report (sys t: uptime)");
