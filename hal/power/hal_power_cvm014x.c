/* CVM014x 低功耗实现 —— 仅 STOP 模式。
 *
 * 进入序列由 SDK 的 PowerDrv_SetPowerMode 承担。HAL 层的职责是进入前的
 * 准入检查与唤醒后的事实报告。
 *
 * 已实测（2026-12-03）：SDK 的 STOP 分支虽然清了 SCB_SCR_SLEEPDEEP，但 PMC
 * 仍会记录 STOP 状态——唤醒后 GetPreviousPmcMode 返回 STOP。此前按 ARM 通用
 * 语义判断"SLEEPDEEP=0 即为 Sleep"是错的，本芯片的 STOP 由 PMC 接管，
 * 不以 SLEEPDEEP 为准。
 *
 * 关键前提：进 WFI 前必须屏蔽 SysTick 中断。1 ms 节拍会把 WFI 立刻唤醒，
 * 表现为"函数秒返回、wake 显示 RUN"，看起来像没进休眠，实际是一直在跑。
 *
 * 唤醒源识别：STOP 靠同步中断唤醒，PMC 的 WKSRC 记录器不参与，因此
 * last_wake_source 通常为 unknown。真正的唤醒来源应由中断层提供（如哪个
 * GPIO 中断触发），不能指望 PMC。 */

#include "autoconfig.h"
#include "hal_power.h"
#include "hal_can.h"
#include "hal_irq.h"
#include "hal_clock.h"
#include "hal_systick.h"
#include "hal_wdg.h"
#include "drivers/power/power_drv.h"
#include "drivers/lpit/lpit_drv.h"
#include "drivers/cpu/irq/irq_drv.h"
#include "lpit_reg.h"
#include "drivers/cpu/cva/CVM014x.h"

static PowerDrvType            s_power;
static uint8_t                 s_inited;
static hal_power_mode_t        s_wake_mode = HAL_POWER_MODE_RUN;
static bool                   s_can0_wake;
static hal_gpio_handle_t      s_wake_pin;
static PowerDrvWakeupFlagType  s_wake_source = POWERDRV_NO_WU;

hal_status_t hal_power_init(void)
{
    PowerDrvPowerModeType prev;

    if (s_inited != 0U) {
        return HAL_OK;
    }
    PowerDrv_Init(&s_power, PMC, ACG);

    /* 启动期先记录"上次是从哪个模式醒来的"，供上层区分冷启动与唤醒。 */
    prev = PowerDrv_GetPreviousPmcMode(&s_power);
    s_wake_mode = (prev == POWERDRV_POWER_MODE_STOP) ? HAL_POWER_MODE_STOP
                                                     : HAL_POWER_MODE_RUN;
    PowerDrv_ClrPreviousPmcMode(&s_power);

    s_inited = 1U;
    return HAL_OK;
}

#if defined(CONFIG_BAREMETAL)
#define LPIT_WAKE_CHANNEL  0U
#define LPIT_WAKE_MASK     (1UL << LPIT_WAKE_CHANNEL)
#define LPIT_TICKS_PER_MS  128U
#define LPIT_MAX_WAKE_MS   10000U

static hal_status_t lpit_wake_start(LpitDrvType *lpit, uint32_t timeout_ms)
{
    LpitDrv_ConfigType module;
    LpitDrv_ChannelConfigType channel;
    hal_status_t st = hal_clock_lpit_wake_set(true);

    if (st != HAL_OK) {
        return st;
    }
    LpitDrv_Init(lpit, LPIT);
    LpitDrv_GetDefaultConfig(&module);
    module.enableRunInLowPower = true;
    LpitDrv_Configure(lpit, &module);

    LpitDrv_GetDefaultChannelConfig(&channel);
    channel.enableStopOnInterrupt = true;
    channel.period = timeout_ms * LPIT_TICKS_PER_MS;
    if (!LpitDrv_ConfigureChannel(lpit, LPIT_WAKE_CHANNEL, &channel)) {
        (void)hal_clock_lpit_wake_set(false);
        return HAL_ERR_HARDWARE;
    }
    LpitDrv_ClearInterruptFlagTimerChannels(lpit, LPIT_WAKE_MASK);
    IrqDrv_ClearPending(LPIT0_Ch0_IRQn);
    IrqDrv_EnableIrq(LPIT0_Ch0_IRQn);
    LpitDrv_StartTimerChannels(lpit, LPIT_WAKE_MASK);
    return HAL_OK;
}

static hal_status_t lpit_wake_stop(LpitDrvType *lpit)
{
    /* STOP 交接全程屏蔽 IRQ，由本函数在恢复中断前清除计时器 IRQ。 */
    IrqDrv_DisableIrq(LPIT0_Ch0_IRQn);
    LpitDrv_StopTimerChannels(lpit, LPIT_WAKE_MASK);
    if (LpitDrv_GetInterruptFlagTimerChannels(lpit, LPIT_WAKE_MASK) != 0U) {
        s_wake_source = POWERDRV_LPIT_WU;
    }
    LpitDrv_DisableTimerChannelInterrupt(lpit, LPIT_WAKE_MASK);
    LpitDrv_ClearInterruptFlagTimerChannels(lpit, LPIT_WAKE_MASK);
    IrqDrv_ClearPending(LPIT0_Ch0_IRQn);
    return hal_clock_lpit_wake_set(false);
}
#endif

hal_status_t hal_power_enter_stop(const hal_power_wake_t *wake)
{
#if defined(CONFIG_BAREMETAL)
    hal_irq_state_t irq;
    hal_status_t st;
    hal_status_t restore;
    uint32_t core_hz = 0U;
    LpitDrvType lpit;
    bool can_armed = false;
    bool pin_pending = false;

    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if (wake == NULL) {
        return HAL_ERR_PARAM;
    }
    if (wake->wake_on_can0 && (wake->lpit_timeout_ms == 0U)) {
        return HAL_ERR_PARAM;
    }
    if (((wake->wake_pin == NULL) && (wake->lpit_timeout_ms == 0U)) ||
        ((wake->wake_pin != NULL) && (wake->event_pending == NULL)) ||
        (wake->lpit_timeout_ms > LPIT_MAX_WAKE_MS)) {
        return HAL_ERR_PARAM;
    }
    if ((__get_IPSR() != 0U) || (__get_PRIMASK() != 0U) ||
        (__get_BASEPRI() != 0U) || (__get_FAULTMASK() != 0U)) {
        return HAL_ERR_BUSY;
    }
    if (hal_wdg_is_enabled()) {
        st = hal_wdg_refresh();
        if (st != HAL_OK) {
            return st;
        }
    }

    irq = hal_irq_save();
    if (wake->wake_pin != NULL) {
        st = hal_gpio_irq_get_pending(wake->wake_pin, &pin_pending);
        if (st != HAL_OK) {
            hal_irq_restore(irq);
            return st;
        }
    }
    if (pin_pending || ((wake->event_pending != NULL) && wake->event_pending())) {
        hal_irq_restore(irq);
        return HAL_ERR_BUSY;
    }
    /* PRIMASK 保留新 IRQ 的 pending 状态；WFI 可被它唤醒，ISR 在恢复后运行。 */
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
    s_wake_mode = HAL_POWER_MODE_RUN;
    s_wake_source = POWERDRV_NO_WU;
    s_can0_wake = false;
    s_wake_pin = NULL;
    /* CAN0 当前以 APB 为协议时钟，休眠期间保留其 500 kbit/s 位时序。 */
    if (wake->wake_on_can0) {
        st = hal_can0_pnet_arm(wake->can0_std_id);
        can_armed = st == HAL_OK;
    } else {
        st = hal_clock_sys_to_firc();
    }
    if ((st == HAL_OK) && (wake->lpit_timeout_ms != 0U)) {
        st = lpit_wake_start(&lpit, wake->lpit_timeout_ms);
    }
    if (st == HAL_OK) {
        PowerDrv_ClrPreviousPmcMode(&s_power);
        __DSB();
        PowerDrv_SetPowerMode(&s_power, POWERDRV_POWER_MODE_STOP);
        __ISB();
        if ((wake->wake_pin != NULL) &&
            (hal_gpio_irq_get_pending(wake->wake_pin, &pin_pending) == HAL_OK) &&
            pin_pending) {
            s_wake_pin = wake->wake_pin;
        }
        s_wake_mode = (PowerDrv_GetPreviousPmcMode(&s_power) == POWERDRV_POWER_MODE_STOP)
                    ? HAL_POWER_MODE_STOP : HAL_POWER_MODE_RUN;
        s_wake_source = PowerDrv_GetWakeupSource(&s_power);
        PowerDrv_ClrAllWakupFlags(&s_power);
        if (wake->lpit_timeout_ms != 0U) {
            st = lpit_wake_stop(&lpit);
        }
        if ((st == HAL_OK) && (s_wake_mode != HAL_POWER_MODE_STOP)) {
            st = HAL_ERR_BUSY;
        }
    }
    /* 即使切换报错，硬件也可能已经换源。用实际 CORE 分频重建节拍。 */
    if (can_armed) {
        hal_status_t can_status = hal_can0_pnet_disarm(&s_can0_wake);

        if (can_status != HAL_OK) {
            st = can_status;
        }
    }
    if ((st == HAL_OK) && !s_can0_wake && (s_wake_pin == NULL) &&
        (s_wake_source != POWERDRV_LPIT_WU)) {
        st = HAL_ERR_BUSY;
    }
    restore = wake->wake_on_can0 ? HAL_OK : hal_clock_sys_restore();
    if ((hal_clock_get_freq(HAL_CLOCK_CORE, &core_hz) != HAL_OK) ||
        (hal_systick_init(core_hz, 1U) != 0)) {
        restore = HAL_ERR_HARDWARE;
    }
    hal_irq_restore(irq);
    return (restore != HAL_OK) ? restore : st;
#else
    (void)wake;
    return HAL_ERR_NOT_SUPPORTED;
#endif
}

hal_power_mode_t hal_power_last_wake_mode(void)
{
    return s_wake_mode;
}

const char *hal_power_last_wake_source_str(void)
{
    if (s_can0_wake) {
        return "CAN0";
    }
    if (s_wake_pin != NULL) {
        return "GPIO";
    }
    switch (s_wake_source) {
    case POWERDRV_PORTA_WU:  return "PORTA";
    case POWERDRV_PORTB_WU:  return "PORTB";
    case POWERDRV_PORTC_WU:  return "PORTC";
    case POWERDRV_PORTD_WU:  return "PORTD";
    case POWERDRV_PORTE_WU:  return "PORTE";
    case POWERDRV_RSTPIN_WU: return "RSTPIN";
    case POWERDRV_RTC_WU:    return "RTC";
    case POWERDRV_LPIT_WU:   return "LPIT";
    case POWERDRV_LPTMR_WU:  return "LPTMR";
    case POWERDRV_CMP_WU:    return "CMP";
    default:                 return "unknown";
    }
}


hal_gpio_handle_t hal_power_last_wake_pin(void)
{
    return s_wake_pin;
}
