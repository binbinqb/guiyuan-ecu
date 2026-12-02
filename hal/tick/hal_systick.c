/* 1 ms 系统时基。实现由 Kconfig 选择：
 *   裸机   —— SysTick 中断累加毫秒计数，向量由本文件提供；
 *   FreeRTOS —— 内核独占 SysTick 与 Tick 计数，这里只做接口映射。
 * 上层（core / ports / 应用）只使用 hal_systick.h，不区分后端。 */

#include "autoconfig.h"
#include "hal_systick.h"
#include "drivers/cpu/cva/CVM014x.h"
#include "drivers/cpu/cmsis/core_cm4.h"

/* init 时缓存，供 delay_us 做周期换算。 */
static uint32_t core_hz;

#if defined(CONFIG_FREERTOS)

#include "FreeRTOS.h"
#include "task.h"

int hal_systick_init(uint32_t core_clock_hz, uint32_t period_ms)
{
    core_hz = core_clock_hz;

    /* 节拍由 configTICK_RATE_HZ 决定，只拒绝与之不一致的周期请求。 */
    return (period_ms == 1000U / configTICK_RATE_HZ) ? 0 : -1;
}

uint32_t hal_systick_ms(void)
{
    return (uint32_t)xTaskGetTickCount();
}

bool hal_systick_elapsed(uint32_t start_ms, uint32_t timeout_ms)
{
    return (uint32_t)(hal_systick_ms() - start_ms) >= timeout_ms;
}

void hal_systick_delay_ms(uint32_t delay_ms)
{
    vTaskDelay(pdMS_TO_TICKS(delay_ms));
}

#else

static volatile uint32_t tick_ms;
static uint32_t tick_period_ms = 1U;

/* SysTick 中断：按配置的节拍周期累加，周期为 1 ms 时等价于每次加 1。 */
void SysTick_Handler(void)
{
    tick_ms += tick_period_ms;
}

int hal_systick_init(uint32_t core_clock_hz, uint32_t period_ms)
{
    if (core_clock_hz == 0U || period_ms == 0U) {
        return -1;
    }

    core_hz = core_clock_hz;
    tick_period_ms = period_ms;
    tick_ms = 0U;
    return (SysTick_Config(core_clock_hz / (1000U * period_ms)) == 0U) ? 0 : -1;
}

uint32_t hal_systick_ms(void)
{
    return tick_ms;
}

bool hal_systick_elapsed(uint32_t start_ms, uint32_t timeout_ms)
{
    return (tick_ms - start_ms) >= timeout_ms;
}

void hal_systick_delay_ms(uint32_t delay_ms)
{
    uint32_t start_ms = tick_ms;

    while ((tick_ms - start_ms) < delay_ms) {
    }
}

#endif

/* 微秒级忙等基于 DWT 周期计数器，与时基来源无关。
 * 只用于 bring-up 和短硬件建立延时，不可放入高频路径。 */
void hal_systick_delay_us(uint32_t delay_us)
{
    uint32_t cycles;
    uint32_t start;

    if (core_hz == 0U) {
        return;
    }
    cycles = (delay_us * (core_hz / 1000000U)) + 1U;

    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0U) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    }
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* 读起始值做差值，不清零计数器：CYCCNT 可能被耗时统计共用。 */
    start = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < cycles) {
    }
}
