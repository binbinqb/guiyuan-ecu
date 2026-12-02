#include "periodic.h"

uint32_t periodic_take(uint32_t now_ms, uint32_t period_ms, uint32_t *last_ms)
{
    uint32_t periods = (now_ms - *last_ms) / period_ms;
    *last_ms += periods * period_ms;
    return periods;
}
