#ifndef CVM0146_SOC_H
#define CVM0146_SOC_H

#define CORE_CLOCK_HZ 120000000UL

#include <stdbool.h>
#include <stdint.h>

bool soc_init(uint32_t xtal_hz);

#endif
