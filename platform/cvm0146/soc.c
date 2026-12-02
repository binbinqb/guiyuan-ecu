#include "soc.h"
#include "hal/gpio.h"
#include "hal/monotonic.h"

#include <stddef.h>

#include "drivers/cpu/cva/CVM014x.h"
#include "drivers/clock/clock_drv.h"
#include "drivers/lpit/lpit_drv.h"
#include "drivers/pins/pins_drv.h"
#include "drivers/wdg/wdg_drv.h"

#define FIRC_HZ 48000000U
#define SIRC_HZ 8000000U
#define TIME_CHANNEL 0U
#define GPIO_OUTPUT 1U

static const struct {
    PortRegType *port;
    GpioRegType *gpio;
    ClockDrv_NamesType clock;
} PORTS[] = {
    [GPIO_PORT_A] = {PORTA, GPIOA, CLOCKDRV_PORTA},
    [GPIO_PORT_B] = {PORTB, GPIOB, CLOCKDRV_PORTB},
    [GPIO_PORT_C] = {PORTC, GPIOC, CLOCKDRV_PORTC},
    [GPIO_PORT_D] = {PORTD, GPIOD, CLOCKDRV_PORTD},
    [GPIO_PORT_E] = {PORTE, GPIOE, CLOCKDRV_PORTE},
};

static ClockDrvType clock_driver;
static PinsDrvType pins[sizeof(PORTS) / sizeof(PORTS[0])];
static LpitDrvType timer;
static uint32_t ticks_per_ms;
static uint32_t last_count;

static bool pause_watchdog_for_evb(void)
{
    WdgDrvType watchdog;
    WdgDrv_ConfigureType config;

    WdgDrv_Init(&watchdog, WDG);
    WdgDrv_GetCurrentConfig(&watchdog, &config);
    if (!config.enable) {
        return true;
    }
    if (!config.updateEnable) {
        return false;
    }

    WdgDrv_Disable(&watchdog);
    WdgDrv_GetCurrentConfig(&watchdog, &config);
    return !config.enable;
}

static bool init_clock(ClockDrvType *clock, uint32_t xtal_hz)
{
    ClockDrv_InitParamsType params = {
        .fircFreq = FIRC_HZ,
        .sircFreq = SIRC_HZ,
        .xtalClkFreq = xtal_hz,
    };
    ClockDrv_ModuleClkConfigType module = {.gating = true, .div = 1U};
    uint32_t core_hz;

    ClockDrv_Init(clock, ACG, APC, SCG, PCC, &params);
    if (!ClockDrv_GetFreq(clock, CLOCKDRV_CORE, &core_hz) ||
        core_hz != CORE_CLOCK_HZ ||
        !ClockDrv_ConfigureClock(clock, CLOCKDRV_SIRC_DIV2, &module)) {
        return false;
    }

    module.source = CLOCKDRV_SIRC_DIV2;
    return ClockDrv_ConfigureClock(clock, CLOCKDRV_LPIT, &module);
}

bool soc_init(uint32_t xtal_hz)
{
    LpitDrv_ConfigType config;
    LpitDrv_ChannelConfigType channel;
    uint32_t timer_hz;

    /* The standalone heartbeat runs before watchdog supervision is available. */
    if (!pause_watchdog_for_evb() || !init_clock(&clock_driver, xtal_hz) ||
        !ClockDrv_GetFreq(&clock_driver, CLOCKDRV_LPIT, &timer_hz) ||
        timer_hz < 1000U || timer_hz % 1000U != 0U) {
        return false;
    }

    LpitDrv_Init(&timer, LPIT);
    LpitDrv_GetDefaultConfig(&config);
    config.enableRunInLowPower = true;
    LpitDrv_Configure(&timer, &config);
    LpitDrv_GetDefaultChannelConfig(&channel);
    if (!LpitDrv_ConfigureChannel(&timer, TIME_CHANNEL, &channel)) {
        return false;
    }

    ticks_per_ms = timer_hz / 1000U;
    LpitDrv_SetTimerPeriodByCount(&timer, TIME_CHANNEL, UINT32_MAX);
    LpitDrv_StartTimerChannels(&timer, 1U << TIME_CHANNEL);
    return LpitDrv_GetCurrentTimerCount(&timer, TIME_CHANNEL, &last_count);
}

bool gpio_output_init(const gpio_output_t *output, bool active)
{
    if (output == NULL || (unsigned)output->port >= sizeof(PORTS) / sizeof(PORTS[0]) ||
        output->pin >= 32U) {
        return false;
    }

    gpio_port_t port = output->port;
    PinsDrvType *driver = &pins[port];
    if (driver->gpio == NULL) {
        ClockDrv_ModuleClkConfigType config = {.gating = true};
        if (!ClockDrv_ConfigureClock(&clock_driver, PORTS[port].clock, &config)) {
            return false;
        }
        PinsDrv_Init(driver, PORTS[port].port, PORTS[port].gpio);
    }

    /* Load the output latch before switching the pin to GPIO. */
    PinsDrv_WritePin(driver, output->pin, active != output->active_low);
    PinsDrv_SetPinDirection(driver, output->pin, GPIO_OUTPUT);
    PinsDrv_SetMuxModeSel(driver, output->pin, PINSDRV_MUX_AS_GPIO);
    return true;
}

void gpio_output_toggle(const gpio_output_t *output)
{
    PinsDrv_TogglePin(&pins[output->port], output->pin);
}

uint32_t time_now_ms(void)
{
    static uint32_t time_ms;
    static uint32_t remainder;
    uint32_t count;

    /* The driver accepts every call for the fixed, valid 32-bit channel. */
    (void)LpitDrv_GetCurrentTimerCount(&timer, TIME_CHANNEL, &count);
    uint32_t elapsed = last_count - count;
    last_count = count;
    time_ms += elapsed / ticks_per_ms;
    remainder += elapsed % ticks_per_ms;
    time_ms += remainder / ticks_per_ms;
    remainder %= ticks_per_ms;
    return time_ms;
}
