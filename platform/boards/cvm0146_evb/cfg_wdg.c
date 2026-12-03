#include "cfg_wdg.h"

/* 超时取 2 s：足够覆盖启动期全部初始化与一次 Flash 擦写，又不至于让
 * 真正的死锁拖太久才暴露。窗口模式首版不启用——过早刷新的禁区需要
 * 实测计数行为后再定，避免调试时误触发。
 * 调试暂停不计数：断点停留会超过超时，开着必然复位。 */
const cfg_wdg_t cfg_wdg = {
    .timeout_ms       = 2000U,
    .window_ms        = 0U,
    .irq_before_reset = true,
    .run_in_debug     = false,
    .run_in_stop      = false,
};
