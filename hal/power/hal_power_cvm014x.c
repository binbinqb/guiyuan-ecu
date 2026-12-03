/* CVM014x 低功耗模式实现。
 *
 * 进入序列由 SDK 的 PowerDrv_SetPowerMode 承担：
 *   STOP    —— 清 SLEEPDEEP 后 WFI，任意使能中断均可唤醒。
 *   STANDBY —— 切 ACG 系统时钟源、关 SOSC/PLL、清唤醒标志、置 SLEEPDEEP 后 WFI。
 * HAL 层的职责是进入前的准入检查（唤醒源、看门狗、Flash）与唤醒后的事实报告。
 */

#include "hal_power.h"
#include "hal_wdg.h"
#include "drivers/power/power_drv.h"
#include "drivers/cpu/cva/CVM014x.h"
#include <string.h>

static PowerDrvType s_power;
static uint8_t      s_inited;
static hal_power_mode_t s_wake_mode = HAL_POWER_MODE_RUN;

hal_status_t hal_power_init(void)
{
    if (s_inited != 0U) {
        return HAL_OK;
    }
    PowerDrv_Init(&s_power, PMC, ACG);

    /* 启动期先记录"上次是从哪个模式醒来的"，供上层区分冷启动与唤醒。 */
    {
        PowerDrvPowerModeType prev = PowerDrv_GetPreviousPmcMode(&s_power);

        if (prev == POWERDRV_POWER_MODE_STOP) {
            s_wake_mode = HAL_POWER_MODE_STOP;
        } else if (prev == POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION) {
            s_wake_mode = HAL_POWER_MODE_STANDBY;
        } else {
            s_wake_mode = HAL_POWER_MODE_RUN;
        }
        PowerDrv_ClrPreviousPmcMode(&s_power);
    }

    s_inited = 1U;
    return HAL_OK;
}

static bool wake_cfg_valid(const hal_power_wake_t *wake)
{
    if (wake == NULL) {
        return false;
    }
    return (wake->wake_on_pin || wake->wake_on_can0 || wake->wake_on_lpit);
}

hal_status_t hal_power_enter_stop(const hal_power_wake_t *wake)
{
    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if (!wake_cfg_valid(wake)) {
        return HAL_ERR_PARAM;   /* 没有唤醒源等于挂死 */
    }

    /* 进 STOP 前喂一次：睡眠时长不可预知，唤醒后由主循环立刻续喂。 */
    if (hal_wdg_is_enabled()) {
        (void)hal_wdg_refresh();
    }

    PowerDrv_SetPowerMode(&s_power, POWERDRV_POWER_MODE_STOP);

    /* WFI 已返回：先清唤醒标志，避免下次误判来源。 */
    PowerDrv_ClrAllWakupFlags(&s_power);
    return HAL_OK;
}

hal_status_t hal_power_enter_standby(const hal_power_wake_t *wake,
                                     bool accept_no_supervision)
{
    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if (!wake_cfg_valid(wake)) {
        return HAL_ERR_PARAM;
    }
    /* 手册：WDG 非唤醒源，不建议在 STANDBY 工作。拒绝"顺手"进入。 */
    if (!accept_no_supervision) {
        return HAL_ERR_PARAM;
    }

    /* 明确关闭看门狗：这一步是"放弃监督"的实质动作，不是副作用。
     * 关不掉（已锁定）就必须中止休眠，不能带着运行中的 WDG 进 STANDBY。 */
    if (hal_wdg_is_enabled()) {
        if (hal_wdg_disable() != HAL_OK) {
            return HAL_ERR_HARDWARE;
        }
    }

    PowerDrv_SetPowerMode(&s_power, POWERDRV_POWER_MODE_STANDBY_WITH_CPU_RETENTION);

    /* 正常路径下不会返回：STANDBY 唤醒后经复位重建。 */
    return HAL_OK;
}

hal_power_mode_t hal_power_last_wake_mode(void)
{
    return s_wake_mode;
}
