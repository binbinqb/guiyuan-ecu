#include <assert.h>
#include <stdint.h>

#include "periodic.h"

int main(void)
{
    uint32_t last_ms = 100U;

    assert(periodic_take(109U, 10U, &last_ms) == 0U && last_ms == 100U);
    assert(periodic_take(110U, 10U, &last_ms) == 1U && last_ms == 110U);
    assert(periodic_take(146U, 10U, &last_ms) == 3U && last_ms == 140U);

    last_ms = UINT32_MAX - 4U;
    assert(periodic_take(4U, 10U, &last_ms) == 0U);
    assert(periodic_take(5U, 10U, &last_ms) == 1U && last_ms == 5U);
    return 0;
}
