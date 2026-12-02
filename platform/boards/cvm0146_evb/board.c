#include "board.h"
#include "soc.h"
#include "hal/gpio.h"

#define XTAL_HZ 16000000U
static const gpio_output_t LED = {
    .port = GPIO_PORT_D,
    .pin = 1U,
    .active_low = true,
};

bool board_init(void)
{
    return soc_init(XTAL_HZ) && gpio_output_init(&LED, false);
}

void board_toggle_led(void)
{
    gpio_output_toggle(&LED);
}
