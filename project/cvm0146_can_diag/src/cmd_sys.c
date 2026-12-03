/* 项目级系统命令：报告启动错误、漏周期、时基来源与关键时钟。
 * 这些状态只在本工程有意义，因此放在 project 下，不进 hal。 */

#include "autoconfig.h"
#include "cfg_gpio.h"
#include "core_time.h"
#include "hal_clock.h"
#if defined(CONFIG_BAREMETAL)
#include "hal_reset.h"
#endif
#include "hal_gpio.h"
#include "hal_sh.h"
#include "hal_irq.h"
#include "hal_power.h"
#include "hal_systick.h"
#include "hal_wdg.h"
#include <string.h>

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

/* 唤醒回调：只做计数，STOP 返回后由命令本身打印结果。 */
#if defined(CONFIG_BAREMETAL)
static volatile uint32_t s_wake_events;

static bool stop_event_pending(void)
{
    return (s_wake_events != 0U) || (hal_gpio_read(&gpio_BTN1) != 1);
}

static void stop_wake_cb(hal_gpio_handle_t pin)
{
    (void)pin;
    s_wake_events++;
}
#endif

static int cmd_sys(int argc, char *argv[])
{
    uint32_t core_hz = 0U;
    uint32_t apb_hz = 0U;

    (void)argv;

    if (argc == 2 && argv[1][0] == 't') {
        hal_sh_print("uptime = %u ms\r\n", (unsigned)time_now_ms());
        return 0;
    }
    /* 关中断忙等：暴露单一时基的固有特性——中断被屏蔽期间不累加毫秒。 */
    if ((argc == 3) && (argv[1][0] == 'b')) {
        uint32_t busy_ms = parse_u32(argv[2]);
        time_ms_t t0 = time_now_ms();

        hal_irq_critical_enter();
        hal_systick_delay_us(busy_ms * 1000U);
        hal_irq_critical_exit();
        hal_sh_print("busy %u ms, irq off: delta = %u ms\r\n",
                     (unsigned)busy_ms, (unsigned)(time_now_ms() - t0));
        return 0;
    }
    if ((argc == 2) && (strcmp(argv[1], "p") == 0)) {
#if defined(CONFIG_BAREMETAL)
        const hal_power_wake_t wake = {
            .wake_on_can0 = true,
            .can0_std_id = 0x321U,
            .lpit_timeout_ms = 1500U,
        };
        hal_status_t st;

        if (hal_gpio_read(&gpio_CAN0_STB) != 0) {
            hal_sh_print("stop: CAN0 transceiver must be in normal mode\r\n");
            return 0;
        }
        hal_sh_print("entering STOP, CAN0 std=0x321, LPIT=1500 ms\r\n");
        st = hal_power_enter_stop(&wake);
        hal_sh_print("STOP st=%d src=%s\r\n", (int)st, hal_power_last_wake_source_str());
#else
        hal_sh_print("STOP requires bare-metal runtime\r\n");
#endif
        return 0;
    }
    if (((argc == 2) || (argc == 3)) && (strcmp(argv[1], "s") == 0)) {
#if defined(CONFIG_BAREMETAL)
        hal_power_wake_t wake = {0};
        hal_status_t st;

        if (argc == 3) {
            size_t len = strlen(argv[2]);

            if ((len == 0U) || (len > 5U) ||
                (strspn(argv[2], "0123456789") != len)) {
                hal_sh_print("usage: sys s [1..10000 ms]\r\n");
                return 0;
            }
            wake.lpit_timeout_ms = parse_u32(argv[2]);
            if ((wake.lpit_timeout_ms == 0U) || (wake.lpit_timeout_ms > 10000U)) {
                hal_sh_print("usage: sys s [1..10000 ms]\r\n");
                return 0;
            }
            hal_sh_print("entering STOP, LPIT timeout=%u ms\r\n",
                         (unsigned)wake.lpit_timeout_ms);
        } else {
            wake.wake_pin = &gpio_BTN1;
            wake.event_pending = stop_event_pending;
            s_wake_events = 0U;
            if (hal_gpio_irq_config(&gpio_BTN1, HAL_GPIO_IRQ_FALLING, stop_wake_cb) != HAL_OK ||
                hal_gpio_irq_enable(&gpio_BTN1) != HAL_OK) {
                hal_sh_print("stop: cannot arm BTN1 wakeup\r\n");
                return 0;
            }
            hal_sh_print("entering STOP, press S2 to wake...\r\n");
        }

        st = hal_power_enter_stop(&wake);
        if (wake.wake_pin != NULL) {
            (void)hal_gpio_irq_disable(&gpio_BTN1);
        }
        if (st != HAL_OK) {
            hal_sh_print("STOP incomplete: st=%d\r\n", (int)st);
            return 0;
        }
        hal_sh_print("back from STOP (st=%d), wake=STOP src=%s pin=%s irq=%u\r\n",
                     (int)st, hal_power_last_wake_source_str(),
                     (hal_power_last_wake_pin() == &gpio_BTN1) ? "BTN1" : "-",
                     (wake.wake_pin != NULL) ? (unsigned)s_wake_events : 0U);
#else
        hal_sh_print("STOP requires bare-metal runtime\r\n");
#endif
        return 0;
    }
    /* 时钟切换自检：切 FIRC → 读回 → 切回 PLL → 读回。
     * 打印放在恢复之后，避免 APB 变化期间输出乱码。 */
    if ((argc == 2) && (argv[1][0] == 'c')) {
        uint32_t before = 0U;
        uint32_t on_firc = 0U;
        uint32_t after = 0U;
        hal_status_t s1;
        hal_status_t s2;

        (void)hal_clock_get_freq(HAL_CLOCK_SYS, &before);
        s1 = hal_clock_sys_to_firc();
        if (s1 == HAL_OK) {
            (void)hal_clock_get_freq(HAL_CLOCK_SYS, &on_firc);
        }
        s2 = hal_clock_sys_restore();
        if (s2 == HAL_OK) {
            (void)hal_clock_get_freq(HAL_CLOCK_SYS, &after);
        }
        hal_sh_print("sys: %u -> firc %u (st=%d) -> back %u (st=%d)\r\n",
                     (unsigned)before, (unsigned)on_firc, (int)s1,
                     (unsigned)after, (int)s2);
        return 0;
    }
    if (argc >= 2) {
        hal_sh_print("usage: sys [t | b <ms> | s [ms] | p | c]\r\n");
        return 0;
    }

    hal_sh_print("timebase  = SysTick 1 ms (single reference)\r\n");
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
        hal_power_mode_t m = hal_power_last_wake_mode();

        hal_sh_print("last wake = %s\r\n", (m == HAL_POWER_MODE_STOP) ? "STOP" : "RUN");
        hal_sh_print("wake src  = %s\r\n", hal_power_last_wake_source_str());
    }
    hal_sh_print("heartbeat = %u ms\r\n", (unsigned)CONFIG_HEARTBEAT_MS);
    hal_sh_print("missed    = %u\r\n", (unsigned)missed_periods);
    hal_sh_print("start_err = %u\r\n", (unsigned)startup_error);
    return 0;
}

HAL_SH_EXPORT_CMD(sys, cmd_sys, "sys -- runtime time base and clock report (sys t: uptime)");
