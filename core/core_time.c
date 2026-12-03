#include "core_time.h"
#include "hal_timer.h"

/* 唯一写入者：Runtime 的 time_update()。 */
static volatile time_ms_t now_ms;
static uint32_t           prev_raw;
static uint32_t           remainder;
static uint32_t           freq_hz;
static uint8_t            inited;

uint32_t time_raw_to_ms(uint32_t delta_raw, uint32_t freq_hz, uint32_t *remainder)
{
    uint64_t scaled;
    uint32_t ms;

    if ((freq_hz == 0U) || (remainder == NULL)) {
        return 0U;
    }
    /* 64 位中间值：delta 最大 2^32-1，乘 1000 不会溢出。 */
    scaled = ((uint64_t)delta_raw * 1000U) + (uint64_t)*remainder;
    ms = (uint32_t)(scaled / freq_hz);
    *remainder = (uint32_t)(scaled % freq_hz);
    return ms;
}

hal_status_t time_init(void)
{
    hal_timer_counter_info_t info;

    if (hal_timer_timebase_get_info(&info) != HAL_OK) {
        return HAL_ERR_HARDWARE;
    }
    if (info.freq_hz == 0U) {
        return HAL_ERR_HARDWARE;
    }

    freq_hz   = info.freq_hz;
    prev_raw  = hal_timer_timebase_raw();
    remainder = 0U;
    now_ms    = 0U;
    inited    = 1U;
    return HAL_OK;
}

void time_update(void)
{
    uint32_t raw;
    uint32_t delta;
    uint32_t step;

    if (inited == 0U) {
        return;
    }

    raw   = hal_timer_timebase_raw();
    delta = raw - prev_raw;   /* 无符号模差，计数器回绕自然处理 */
    prev_raw = raw;

    if (delta == 0U) {
        return;
    }

    step = time_raw_to_ms(delta, freq_hz, &remainder);
    if (step != 0U) {
        now_ms += step;
    }
}

time_ms_t time_now_ms(void)
{
    return now_ms;
}
