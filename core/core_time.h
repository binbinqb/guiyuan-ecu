#ifndef CORE_TIME_H
#define CORE_TIME_H

#include <stdint.h>

typedef uint32_t time_ms_t;
#define TIME_MAX_SPAN_MS (UINT32_MAX / 2U)

void time_tick(uint32_t period_ms);
time_ms_t time_now_ms(void);

#endif
