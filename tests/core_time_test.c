/* Core Time 单元测试。裸机唯一时基是 SysTick 中断累加，
 * 因此这里只测累加与回绕语义，不需要硬件。
 *
 * 编译：gcc -I core tests/core_time_test.c core/core_time.c */

#include "core_time.h"
#include <assert.h>

int main(void)
{
    assert(time_now_ms() == 0U);

    /* 1 ms 节拍：逐次累加 */
    time_tick(1U);
    time_tick(10U);
    assert(time_now_ms() == 11U);

    /* 32 位无符号回绕：模差仍然正确 */
    time_tick(UINT32_MAX - 12U);
    time_ms_t start = time_now_ms();
    time_tick(5U);
    assert(time_now_ms() == 3U);
    assert(time_now_ms() - start == 5U);

    /* period_ms 大于 1 时按实际间隔累加 */
    time_ms_t before = time_now_ms();
    time_tick(7U);
    assert(time_now_ms() - before == 7U);

    return 0;
}
