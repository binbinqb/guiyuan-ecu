/* 项目级系统命令：报告启动错误、漏周期、时基来源与关键时钟。
 * 这些状态只在本工程有意义，因此放在 project 下，不进 hal。 */

#include "autoconfig.h"
#include "core_time.h"
#include "hal_clock.h"
#if defined(CONFIG_BAREMETAL)
#include "hal_reset.h"
#endif
#include "hal_sh.h"
#include "hal_irq.h"
#include "hal_power.h"
#include "hal_systick.h"
#include "hal_timer.h"
#include "hal_wdg.h"

/* 由 main.c 维护。 */
extern volatile uint32_t startup_error;
extern volatile uint32_t missed_periods;

static uint32_t parse_u32(const char *s)
{
    uint32_t v = 0U;

    while ((*s >= '0') && (*s <= '9')) {
        v = (v * 10U) + (uint32_t)(*s - '0');
        s++;
    }
    return v;
}

static int cmd_sys(int argc, char *argv[])
{
    uint32_t core_hz = 0U;
    uint32_t apb_hz = 0U;
    hal_timer_counter_info_t tb;

    (void)argv;

    if (argc == 2 && argv[1][0] == 't') {
        hal_sh_print("uptime = %u ms\r\n", (unsigned)time_now_ms());
        return 0;
    }
    /* 关中断忙等：验证权威时基不依赖中断调度（TIM-05）。 */
    if ((argc == 3) && (argv[1][0] == 'b')) {
        uint32_t busy_ms = parse_u32(argv[2]);
        time_ms_t t0;

        time_update();
        t0 = time_now_ms();
        hal_irq_critical_enter();
        hal_systick_delay_us(busy_ms * 1000U);
        hal_irq_critical_exit();
        /* 与 Runtime 同一上下文，先采样一次才能看到忙等期间的时间。 */
        time_update();
        hal_sh_print("busy %u ms, irq off: delta = %u ms\r\n",
                     (unsigned)busy_ms, (unsigned)(time_now_ms() - t0));
        return 0;
    }
    if (argc >= 2) {
        hal_sh_print("usage: sys [t | b <ms>]\r\n");
        return 0;
    }

    if (hal_timer_timebase_get_info(&tb) == HAL_OK) {
        hal_sh_print("timebase  = timer %u Hz / %u bit\r\n",
                     (unsigned)tb.freq_hz, (unsigned)tb.counter_bits);
        hal_sh_print("wrap      = %u s\r\n",
                     (unsigned)((uint64_t)4294967296ULL / tb.freq_hz));
    } else {
        hal_sh_print("timebase  = unavailable\r\n");
    }
#if defined(CONFIG_BAREMETAL)
    {
        hal_reset_info_t ri;

        if (hal_reset_get_info(&ri) == HAL_OK) {
            hal_sh_print("reset     = %s mask=0x%X\r\n",
                         hal_reset_cause_str(ri.cause), (unsigned)ri.mask);
        }
    }
#endif
    (void)hal_clock_get_freq(HAL_CLOCK_CORE, &core_hz);
    (void)hal_clock_get_freq(HAL_CLOCK_APB, &apb_hz);

    hal_sh_print("uptime    = %u ms\r\n", (unsigned)time_now_ms());
    hal_sh_print("core/apb  = %u / %u Hz\r\n", (unsigned)core_hz, (unsigned)apb_hz);
    hal_sh_print("irq group = %s (%u bit)\r\n",
                 hal_irq_prio_group_valid() ? "ok" : "OUT OF RANGE",
                 (unsigned)__NVIC_PRIO_BITS);
    {
        hal_wdg_status_t w;

        if (hal_wdg_get_status(&w) == HAL_OK) {
            hal_sh_print("wdg       = %s timeout=%u ms window=%u ms\r\n",
                         w.enabled ? "running" : "stopped",
                         (unsigned)w.timeout_ms, (unsigned)w.window_ms);
        } else {
            hal_sh_print("wdg       = not managed by HAL\r\n");
        }
    }
    {
        static const char *const names[] = { "RUN", "STOP", "STANDBY" };
        hal_power_mode_t m = hal_power_last_wake_mode();

        hal_sh_print("last wake = %s\r\n",
                     ((unsigned)m < 3U) ? names[m] : "?");
    }
    hal_sh_print("heartbeat = %u ms\r\n", (unsigned)CONFIG_HEARTBEAT_MS);
    hal_sh_print("missed    = %u\r\n", (unsigned)missed_periods);
    hal_sh_print("start_err = %u\r\n", (unsigned)startup_error);
    return 0;
}

HAL_SH_EXPORT_CMD(sys, cmd_sys, "sys -- runtime time base and clock report (sys t: uptime)");
