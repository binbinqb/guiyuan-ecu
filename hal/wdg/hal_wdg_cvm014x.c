/* CVM014x 看门狗。
 *
 * SDK 的 WdgDrv_Configure 返回 void，失败无法通过返回值感知，所以配置后
 * 一律回读 GetCurrentConfig 比对落位结果。
 *
 * 时间换算：SDK 默认时钟源为 WDGDRV_CLK_SRC_LPO128K，即 LPO 128 kHz。
 * 启用 256 预分频后计数频率为 128000/256 = 500 Hz，1 tick = 2 ms，
 * 2000 ms 只需 1000 个计数，远离计数字段上限。若关闭预分频或改
 * clkSource，本值必须同步调整。LPO 是片上 RC，实际频率有偏差，
 * 超时只保证数量级正确，不保证毫秒级精度。 */
#define WDG_PRESCALER_256  (1U)
#define WDG_TICK_HZ        (128000U / 256U)

#include "hal_wdg.h"
#include "cfg_wdg.h"
#include "drivers/wdg/wdg_drv.h"
#include "drivers/cpu/cva/CVM014x.h"
#include <string.h>

static WdgDrvType s_wdg;
static uint8_t    s_inited;
static uint8_t    s_started;

static uint32_t ms_to_ticks(uint32_t ms)
{
    return (uint32_t)(((uint64_t)ms * (uint64_t)WDG_TICK_HZ) / 1000U);
}

static uint32_t ticks_to_ms(uint32_t ticks)
{
    return (uint32_t)(((uint64_t)ticks * 1000U) / (uint64_t)WDG_TICK_HZ);
}

hal_status_t hal_wdg_init(void)
{
    WdgDrv_ConfigureType cfg;
    WdgDrv_ConfigureType rb;

    WdgDrv_Init(&s_wdg, WDG);
    WdgDrv_GetDefaultConfig(&cfg);

    cfg.enable          = 1U;
    cfg.prescalerEnable = WDG_PRESCALER_256;
    cfg.winEnable       = (cfg_wdg.window_ms != 0U) ? 1U : 0U;
    cfg.timeoutValue    = ms_to_ticks(cfg_wdg.timeout_ms);
    cfg.windowValue     = ms_to_ticks(cfg_wdg.window_ms);
    cfg.intEnable       = cfg_wdg.irq_before_reset ? 1U : 0U;
    cfg.debugModeEnable = cfg_wdg.run_in_debug ? 1U : 0U;
    cfg.stopModeEnable  = cfg_wdg.run_in_stop ? 1U : 0U;

    if (cfg.timeoutValue == 0U) {
        return HAL_ERR_PARAM;
    }

    WdgDrv_Configure(&s_wdg, &cfg);

    /* 回读校验：配置没落位就不能宣称看门狗已在工作。 */
    (void)memset(&rb, 0, sizeof(rb));
    WdgDrv_GetCurrentConfig(&s_wdg, &rb);
    if ((rb.enable == 0U) || (rb.timeoutValue != cfg.timeoutValue)) {
        return HAL_ERR_HARDWARE;
    }

    s_inited  = 1U;
    s_started = 1U;
    return HAL_OK;
}

hal_status_t hal_wdg_start(void)
{
    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if (s_started == 0U) {
        WdgDrv_Enable(&s_wdg);
        s_started = 1U;
    }
    return HAL_OK;
}

hal_status_t hal_wdg_refresh(void)
{
    WdgDrv_ConfigureType cur;

    if ((s_inited == 0U) || (s_started == 0U)) {
        return HAL_ERR_NOT_READY;
    }

    /* 窗口模式下过早刷新会被判为故障，这里用当前计数判断是否已过窗口下限。 */
    (void)memset(&cur, 0, sizeof(cur));
    WdgDrv_GetCurrentConfig(&s_wdg, &cur);
    if (cur.winEnable != 0U) {
        uint32_t cnt = WdgDrv_GetCnt(&s_wdg);

        if (cnt < cur.windowValue) {
            return HAL_ERR_HARDWARE;   /* 仍在窗口禁区内，本次不刷新 */
        }
    }

    WdgDrv_Refresh(&s_wdg);
    return HAL_OK;
}

hal_status_t hal_wdg_get_status(hal_wdg_status_t *status)
{
    WdgDrv_ConfigureType cur;

    if (status == NULL) {
        return HAL_ERR_PARAM;
    }
    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }

    (void)memset(&cur, 0, sizeof(cur));
    WdgDrv_GetCurrentConfig(&s_wdg, &cur);

    status->enabled        = (cur.enable != 0U);
    status->update_allowed = (cur.updateEnable != 0U);
    status->window_enabled = (cur.winEnable != 0U);
    status->timeout_ms     = ticks_to_ms(cur.timeoutValue);
    status->window_ms      = ticks_to_ms(cur.windowValue);
    return HAL_OK;
}

bool hal_wdg_is_enabled(void)
{
    return (s_started != 0U);
}

hal_status_t hal_wdg_disable(void)
{
    WdgDrv_ConfigureType cur;

    if (s_inited == 0U) {
        return HAL_ERR_NOT_INIT;
    }

    WdgDrv_Disable(&s_wdg);

    /* 回读确认真的关了：锁定状态下 Disable 可能无效。 */
    (void)memset(&cur, 0, sizeof(cur));
    WdgDrv_GetCurrentConfig(&s_wdg, &cur);
    if (cur.enable != 0U) {
        return HAL_ERR_HARDWARE;
    }

    s_started = 0U;
    return HAL_OK;
}
