#include "board.h"
#include "autoconfig.h"
#if defined(CONFIG_BAREMETAL)
#include "hal_reset.h"
#include "hal_cmu.h"
#endif
#include "cfg_gpio.h"
#include "core_time.h"
#include "hal_can.h"
#include "hal_clock.h"
#include "hal_comm.h"
#include "hal_gpio.h"
#include "hal_irq.h"
#include "hal_sh.h"
#include "hal_systick.h"
#include "hal_power.h"
#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_wdg.h"
#include "soc.h"

bool board_init(void)
{
    uint32_t core_hz;

#if defined(CONFIG_BAREMETAL)
    if (hal_reset_init() != HAL_OK) {
        return false;
    }
#endif
    /* 看门狗所有权：启用 HAL WDG 时由它接管，否则沿用 bring-up 的关闭策略。
     * 已启用且锁定的看门狗不允许被静默关闭，因此两条路径互斥。 */
#if defined(CONFIG_WDG)
    if (hal_wdg_init() != HAL_OK) {
        return false;
    }
#else
    if (!soc_disable_watchdog()) {
        return false;
    }
#endif
    /* 时钟树由 SystemInit 建立，这里只做只读自检和外设时钟门控。 */
    if (hal_clock_init() != HAL_OK || hal_clock_cfg_apply() != HAL_OK) {
        return false;
    }
    if (hal_clock_get_freq(HAL_CLOCK_CORE, &core_hz) != HAL_OK) {
        return false;
    }
    if (hal_systick_init(core_hz, 1U) != 0) {
        return false;
    }
    /* 权威时基：LPIT 自由运行计数。失败就不能继续——
     * Core Time 没有可信来源，任何依赖时间的逻辑都会失真。 */
    if (hal_timer_timebase_init() != HAL_OK) {
        return false;
    }
    if (time_init() != HAL_OK) {
        return false;
    }
    /* 只做绑定与"上次唤醒来源"记录，不进入任何低功耗模式。 */
    if (hal_power_init() != HAL_OK) {
        return false;
    }
    hal_irq_init();
#if defined(CONFIG_BAREMETAL)
    if (hal_cmu_init() != HAL_OK) {
        return false;
    }
#endif
    /* 顺序依赖：引脚复用先于 UART / CAN 初始化，UART 先于 shell 绑定。 */
    if (hal_gpio_init() != HAL_OK) {
        return false;
    }
    /* TJA1044 的 STB 低电平为工作态，进 normal 后再启动控制器。
     * CAN 失败不阻断启动：shell 必须先可用，否则台架上无从判断故障点。
     * 实际状态用 `can list` 查看。 */
    hal_gpio_write(&gpio_CAN0_STB, 0);
    (void)hal_can_start_all();
    if (hal_uart_start() != HAL_OK) {
        return false;
    }
    return hal_sh_port_init(&hal_uart2) == HAL_OK;
}

/* 蓝色 LED 作心跳，红绿两色留给 shell 命令做输出验证。 */
void board_toggle_led(void)
{
    hal_gpio_toggle(&gpio_LED_B);
}
