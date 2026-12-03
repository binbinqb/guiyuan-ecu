/* CVM014x 低功耗实现 —— 仅 STOP 模式。
 *
 * 进入序列由 SDK 的 PowerDrv_SetPowerMode 承担。HAL 层的职责是进入前的
 * 准入检查（唤醒源、看门狗）与唤醒后的事实报告。
 *
 * 待核实（未解决前不宣称 STOP 已实现）：SDK 的 STOP 分支先清
 * SCB_SCR_SLEEPDEEP 再 WFI。按 ARM 语义 SLEEPDEEP=0 时 WFI 进入的是 Sleep
 * 而非 STOP，与手册所述 STOP 由 PMC 寄存器设置需对齐。见
 * docs/power-capability-matrix.md 第 6 节。 */

#include "hal_power.h"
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

    PowerDrv_SetPowerMode(&s_power, POWERDRV_POWER_MODE_STOP);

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
