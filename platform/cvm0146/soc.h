#ifndef CVM0146_SOC_H
#define CVM0146_SOC_H

#include <stdbool.h>

/* SystemInit 在定义 _USE_EXT_OSC_ 时把 PLL 配置到该频率，
 * hal_clock_init() 的自检以此为准，FreeRTOS 的 tick 重装值也由它推算。 */
#define CORE_CLOCK_HZ 120000000UL

/* EVB 样板策略：独立心跳运行时尚无健康监督，显式关闭看门狗。
 * 产品固件由健康监督统一喂狗，不调用本函数。 */
bool soc_disable_watchdog(void);

#endif
