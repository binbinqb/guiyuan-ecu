/* LPIT 通道 0 作为系统自由运行计数。
 *
 * 为什么用 LPIT：32 位周期计数，不占内核 SysTick（RTOS 要用），
 * 且与 PWM/ADC 的触发资源无关。文档 9.2 指定的三个接口在此落地。
 *
 * 计数方向：LPIT 从 period 递减到 0 后重装，属硬件递减计数。
 * 这里取 period = 0xFFFFFFFF 并返回 period - count，得到 32 位递增计数，
 * 与本文件对外声明的"单调递增"一致，回绕由无符号减法自然处理。 */

#include "hal_timer.h"
#include "hal_clock.h"
#include "drivers/lpit/lpit_drv.h"
#include "drivers/cpu/cva/CVM014x.h"
#include <string.h>

#define TIMEBASE_CHANNEL   (0U)
#define TIMEBASE_PERIOD    (0xFFFFFFFFUL)
#define TIMEBASE_BITS      (32U)
#define TIMEBASE_IRQ_MASK  (1UL << TIMEBASE_CHANNEL)

static LpitDrvType s_lpit;
static uint32_t    s_freq_hz;
static uint8_t     s_inited;

hal_status_t hal_timer_timebase_init(void)
{
    LpitDrv_ConfigType        cfg;
    LpitDrv_ChannelConfigType ch;
    uint32_t                  freq = 0U;

    if (s_inited != 0U) {
        return HAL_OK;
    }
    if ((hal_clock_get_freq(HAL_CLOCK_LPIT, &freq) != HAL_OK) || (freq == 0U)) {
        return HAL_ERR_HARDWARE;
    }

    LpitDrv_Init(&s_lpit, LPIT);

    /* 调试与低功耗下继续计数：断点停留时间才不会在恢复后凭空丢失。 */
    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.enableRunInDebug    = true;
    cfg.enableRunInLowPower = true;
    LpitDrv_Configure(&s_lpit, &cfg);

    (void)memset(&ch, 0, sizeof(ch));
    ch.timerMode             = LPITDRV_PERIODIC_COUNTER;
    ch.period                = TIMEBASE_PERIOD;
    ch.triggerSource         = LPITDRV_TRIGGERSOURCE_INTERNAL;
    ch.enableReloadOnTrigger = false;
    ch.enableStopOnInterrupt = false;
    if (!LpitDrv_ConfigureChannel(&s_lpit, TIMEBASE_CHANNEL, &ch)) {
        return HAL_ERR_HARDWARE;
    }

    /* 只做自由运行计数，通道中断保持关闭，不产生 ISR。 */
    LpitDrv_SetTimerPeriodByCount(&s_lpit, TIMEBASE_CHANNEL, TIMEBASE_PERIOD);
    LpitDrv_StartTimerChannels(&s_lpit, TIMEBASE_IRQ_MASK);

    s_freq_hz = freq;
    s_inited  = 1U;
    return HAL_OK;
}

uint32_t hal_timer_timebase_raw(void)
{
    uint32_t count = 0U;

    if (s_inited == 0U) {
        return 0U;
    }
    if (!LpitDrv_GetCurrentTimerCount(&s_lpit, TIMEBASE_CHANNEL, &count)) {
        return 0U;
    }
    return TIMEBASE_PERIOD - count;
}

hal_status_t hal_timer_timebase_get_info(hal_timer_counter_info_t *info)
{
    if ((info == NULL) || (s_inited == 0U)) {
        return HAL_ERR_PARAM;
    }
    info->freq_hz      = s_freq_hz;
    info->counter_bits = TIMEBASE_BITS;
    return HAL_OK;
}
