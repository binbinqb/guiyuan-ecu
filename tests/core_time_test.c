/* Core Time 换算单元测试。只测纯函数 time_raw_to_ms，不需要硬件。
 * 编译：gcc -I core -I hal/include tests/core_time_test.c core/core_time.c
 * core_time.c 里的硬件调用在测试中不链接，故此处不调 time_init。 */

#include "core_time.h"
#include <assert.h>

int main(void)
{
    uint32_t remainder = 0U;

    /* 1 kHz：1 个原始计数正好 1 ms */
    assert(time_raw_to_ms(1U, 1000U, &remainder) == 1U);
    assert(time_raw_to_ms(10U, 1000U, &remainder) == 10U);
    assert(remainder == 0U);

    /* 60 MHz：1 个计数不足 1 ms，攒满 60000 个才算 1 ms */
    remainder = 0U;
    assert(time_raw_to_ms(59999U, 60000000U, &remainder) == 0U);
    assert(time_raw_to_ms(1U, 60000000U, &remainder) == 1U);
    assert(remainder == 0U);

    /* 余数跨次累积：两次各半个毫秒，第二次应折出 1 ms */
    remainder = 0U;
    assert(time_raw_to_ms(30000U, 60000000U, &remainder) == 0U);
    assert(time_raw_to_ms(30000U, 60000000U, &remainder) == 1U);

    /* 回绕：差值用无符号模差，0xFFFFFFF0 → 0x10 应为 32 */
    remainder = 0U;
    assert(time_raw_to_ms(0x00000010U - 0xFFFFFFF0U, 1000U, &remainder) == 32U);

    /* 非法输入不产生更新 */
    remainder = 0U;
    assert(time_raw_to_ms(100U, 0U, &remainder) == 0U);
    assert(time_raw_to_ms(100U, 1000U, NULL) == 0U);

    return 0;
}
