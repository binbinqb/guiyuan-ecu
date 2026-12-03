#include "core_time.h"
#include <assert.h>

int main(void)
{
    assert(time_now_ms() == 0U);
    time_tick(1U);
    time_tick(10U);
    assert(time_now_ms() == 11U);
    time_tick(UINT32_MAX - 12U);
    time_ms_t start = time_now_ms();
    time_tick(5U);
    assert(time_now_ms() == 3U);
    assert(time_now_ms() - start == 5U);
    return 0;
}
