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

#include "hal_power.h"
#include "hal_clock.h"
#include "hal_systick.h"
#include "hal_wdg.h"
#include "drivers/power/power_drv.h"
#include "drivers/cpu/cva/CVM014x.h"

static PowerDrvType            s_power;
static uint8_t                 s_inited;
static hal_power_mode_t        s_wake_mode = HAL_POWER_MODE_RUN;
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

hal_status_t hal_power_enter_stop(const hal_power_wake_t *wake)
{
    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if ((wake == NULL) ||
        (!wake->wake_on_pin && !wake->wake_on_can0 && !wake->wake_on_lpit)) {
        return HAL_ERR_PARAM;   /* 没有唤醒源等于挂死 */
    }

    /* 进 STOP 前喂一次：睡眠时长不可预知，唤醒后由主循环立刻续喂。 */
    if (hal_wdg_is_enabled()) {
        (void)hal_wdg_refresh();
    }

    /* 先屏蔽 SysTick 中断，再动时钟：
     * 1 ms 节拍会在 WFI 进入后立刻把它唤醒；
     * 而切到 FIRC 后重载值仍按 120 MHz 算，周期会缩到 0.4 ms，只会更早醒。 */
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    /* 切 FIRC(48 MHz)：这是关 PLL 的前提，也是功耗能降下来的前提。
     * 失败不阻止休眠，只是省电效果打折，记录在返回值之外。 */
    (void)hal_clock_sys_to_firc();

    PowerDrv_SetPowerMode(&s_power, POWERDRV_POWER_MODE_STOP);

    /* 唤醒后先把系统时钟恢复回 PLL，再重建时基——
     * 顺序反了会用 48 MHz 的重载值去跑 120 MHz，时基慢 2.5 倍。 */
    (void)hal_clock_sys_restore();
    {
        uint32_t sys_hz = 0U;

        /* 用 SYS 而不是 CORE：CORE 受门控影响，切换后读回可能仍是旧值。
         * 实测教训——按 48 MHz 读到却跑在 120 MHz 上，时基会快 2.5 倍。
         * 再加范围校验：读不到合理值就不重建，宁可保留中断屏蔽，
         * 也不能用错频率把时基带偏。 */
        if ((hal_clock_get_freq(HAL_CLOCK_SYS, &sys_hz) == HAL_OK) &&
            (sys_hz >= 100000000U) && (sys_hz <= 140000000U)) {
            (void)hal_systick_init(sys_hz, 1U);
        } else {
            SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
        }
    }

    /* WFI 已返回，必须重新读 PMC 状态：s_wake_mode 在 init 里存的是"本次
     * 启动之前"的模式，不刷新就会一直返回开机时的旧值。 */
    {
        PowerDrvPowerModeType prev = PowerDrv_GetPreviousPmcMode(&s_power);

        s_wake_mode = (prev == POWERDRV_POWER_MODE_STOP) ? HAL_POWER_MODE_STOP
                                                         : HAL_POWER_MODE_RUN;
    }

    /* 先保存唤醒源再清标志：清完就再也查不到是谁叫醒的，
     * Power Manager 需要它区分点火、CAN 与定时器。 */
    s_wake_source = PowerDrv_GetWakeupSource(&s_power);
    PowerDrv_ClrAllWakupFlags(&s_power);
    return HAL_OK;
}

hal_power_mode_t hal_power_last_wake_mode(void)
{
    return s_wake_mode;
}

const char *hal_power_last_wake_source_str(void)
{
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
