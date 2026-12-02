#ifndef HAL_MONOTONIC_H
#define HAL_MONOTONIC_H

#include <stdint.h>

/* Runtime context only. Returns milliseconds modulo 2^32.
 * Call at least once per wrap of the underlying hardware counter.
 */
uint32_t time_now_ms(void);

#endif
