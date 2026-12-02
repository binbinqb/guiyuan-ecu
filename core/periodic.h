#ifndef PERIODIC_H
#define PERIODIC_H

#include <stdint.h>

/* period_ms is nonzero. Less than one uint32_t wrap may elapse between calls. */
uint32_t periodic_take(uint32_t now_ms, uint32_t period_ms, uint32_t *last_ms);

#endif
