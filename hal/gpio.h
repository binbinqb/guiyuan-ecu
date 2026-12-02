#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GPIO_PORT_A,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E,
} gpio_port_t;

typedef struct {
    gpio_port_t port;
    uint8_t pin;
    bool active_low;
} gpio_output_t;

/* Board startup, after SoC clocks are ready. Returns false on invalid pin or clock failure. */
bool gpio_output_init(const gpio_output_t *output, bool active);

/* Runtime context. The caller owns this output and has initialized it successfully. */
void gpio_output_toggle(const gpio_output_t *output);

#endif
