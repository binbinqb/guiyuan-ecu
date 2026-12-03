/* 板级看门狗配置。
 *
 * 超时与窗口按"实际时钟 × 分频"折算成毫秒，换算依据见 hal_wdg_cvm014x.c
 * 的 WDG_TICK_HZ。改动时钟源或预分频时必须同步复核这里的时间值。 */

#ifndef CFG_WDG_H
#define CFG_WDG_H

#include "hal_wdg.h"

/** 板级看门狗参数。 */
typedef struct {
    uint32_t timeout_ms;    /**< 超时时间(ms)，到期未刷新产生复位 */
    uint32_t window_ms;     /**< 窗口下限(ms)，0 表示不启用窗口模式 */
    bool     irq_before_reset; /**< 复位前先产生中断(留下故障证据) */
    bool     run_in_debug;  /**< 调试暂停时继续计数(建议 false，否则断点即复位) */
    bool     run_in_stop;   /**< STOP 模式下继续计数 */
} cfg_wdg_t;

extern const cfg_wdg_t cfg_wdg;

#endif /* CFG_WDG_H */
