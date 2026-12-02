#include "hal_cpu.h"
#include "drivers/cpu/cva/CVM014x.h"

void cpu_wait_for_interrupt(void)
{
    __WFI();
}
