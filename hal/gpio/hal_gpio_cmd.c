/**
 * @file    hal_gpio_cmd.c
 * @brief   GPIO shell 调试命令
 * @details 从 gpio_pins 段自动发现引脚，提供 gpio list / gpio <name> [0|1|t] 命令。
 */

#include "hal_gpio.h"
#include "hal_sh.h"
#include <string.h>

/* ── gpio_pins 段边界 (和 hal_gpio.c 一致) ── */
#if defined(__CC_ARM) || (defined(__ARMCC_VERSION) && __ARMCC_VERSION >= 6000000)
    extern const unsigned int gpio_pins$$Base;
    extern const unsigned int gpio_pins$$Limit;
    #define GPIO_START  ((const hal_gpio_entry_t *)&gpio_pins$$Base)
    #define GPIO_END    ((const hal_gpio_entry_t *)&gpio_pins$$Limit)
#elif defined(__ICCARM__)
    #pragma section="gpio_pins"
    #define GPIO_START  ((const hal_gpio_entry_t *)__section_begin("gpio_pins"))
    #define GPIO_END    ((const hal_gpio_entry_t *)__section_end("gpio_pins"))
#elif defined(__GNUC__)
    extern const hal_gpio_entry_t __start_gpio_pins;
    extern const hal_gpio_entry_t __stop_gpio_pins;
    #define GPIO_START  (&__start_gpio_pins)
    #define GPIO_END    (&__stop_gpio_pins)
#else
    #error "unsupported compiler"
#endif

/**
 * @brief   按名称在 gpio_pins 段内查找引脚描述符
 * @param   name 引脚名
 * @return  命中描述符指针；未找到返回 NULL
 */
static const hal_gpio_entry_t *find_pin(const char *name)
{
    for (const hal_gpio_entry_t *p = GPIO_START; p < GPIO_END; p++) {
        if (strcmp(p->name, name) == 0) return p;
    }
    return NULL;
}

/**
 * @brief   后端类型名
 * @param   b 后端枚举
 * @return  可读字符串
 */
static const char *backend_name(hal_gpio_backend_t b)
{
    switch (b) {
    case HAL_GPIO_BE_ONCHIP:  return "ONCHIP";
    case HAL_GPIO_BE_PCA9555: return "PCA9555";
    case HAL_GPIO_BE_MUX:     return "MUX";
    default:                  return "?";
    }
}

/**
 * @brief   判断条目是否为只读（不依赖 ROM 中的 ops 指针，onchip 条目 ops 为 NULL）
 * @param   p 引脚描述符
 * @return  true=只读（write no-op）
 */
static bool is_readonly(const hal_gpio_entry_t *p)
{
    if (p->backend == HAL_GPIO_BE_MUX) {
        return true;   /* mux 通道只读 */
    }
    /* onchip / PCA9555：输出模式才可写 */
    return !HAL_GPIO_IS_OUTPUT(p->mode);
}

/**
 * @brief   列出所有已注册引脚（名称/电平/后端/读写/绑定）
 */
static void cmd_list(void)
{
    hal_sh_print( "%-12s  %-4s  %-8s  %-3s  %s\r\n",
                  "NAME", "LVL", "BACKEND", "RW", "BIND");
    hal_sh_print( "------------  ----  --------  ---  ----------\r\n");
    for (const hal_gpio_entry_t *p = GPIO_START; p < GPIO_END; p++) {
        int v = hal_gpio_read(p);
        hal_sh_print( "%-12s  %-4d  %-8s  %-3s  %s\r\n",
                      p->name, v, backend_name(p->backend),
                      is_readonly(p) ? "RO" : "RW", p->bind);
    }
}

/**
 * @brief   gpio 命令入口：list / read / write / toggle
 * @param   argc 参数个数
 * @param   argv 参数数组
 */
/* 中断事件计数。回调在 ISR 上下文，只做自增，不打印。 */
static volatile uint32_t s_irq_events;

static void irq_count_cb(hal_gpio_handle_t pin)
{
    (void)pin;
    s_irq_events++;
}

static hal_gpio_irq_mode_t parse_irq_mode(const char *s)
{
    if (strcmp(s, "rising") == 0)  return HAL_GPIO_IRQ_RISING;
    if (strcmp(s, "falling") == 0) return HAL_GPIO_IRQ_FALLING;
    if (strcmp(s, "either") == 0)  return HAL_GPIO_IRQ_EITHER;
    if (strcmp(s, "low") == 0)     return HAL_GPIO_IRQ_LOW;
    if (strcmp(s, "high") == 0)    return HAL_GPIO_IRQ_HIGH;
    return HAL_GPIO_IRQ_NONE;
}

static int shell_gpio(int argc, char *argv[])
{
    if (argc < 2) {
        hal_sh_print(
            "gpio list             — list all pins\r\n"
            "gpio <name>           — read pin\r\n"
            "gpio <name> 0|1       — write pin\r\n"
            "gpio <name> t         — toggle pin\r\n"
            "gpio irq              — show irq event count\r\n"
            "gpio irq <name> <rising|falling|either|low|high>\r\n"
            "gpio irq <name> off   — disable irq\r\n");
        return 0;
    }

    if (strcmp(argv[1], "irq") == 0) {
        hal_status_t st;
        const hal_gpio_entry_t *p;
        hal_gpio_irq_mode_t mode;

        if (argc < 3) {
            hal_sh_print("irq events = %u\r\n", (unsigned)s_irq_events);
            return 0;
        }
        p = find_pin(argv[2]);
        if (p == NULL) {
            hal_sh_print("gpio: '%s' not found\r\n", argv[2]);
            return 0;
        }
        if (argc < 4) {
            hal_sh_print("gpio: need mode (rising|falling|either|low|high|off)\r\n");
            return 0;
        }
        if (strcmp(argv[3], "off") == 0) {
            (void)hal_gpio_irq_disable(p);
            hal_sh_print("%s irq off, events = %u\r\n",
                         argv[2], (unsigned)s_irq_events);
            return 0;
        }

        mode = parse_irq_mode(argv[3]);
        if (mode == HAL_GPIO_IRQ_NONE) {
            hal_sh_print("gpio: unknown mode '%s'\r\n", argv[3]);
            return 0;
        }
        st = hal_gpio_irq_config(p, mode, irq_count_cb);
        if (st == HAL_OK) {
            st = hal_gpio_irq_enable(p);
        }
        if (st != HAL_OK) {
            hal_sh_print("%s irq %s failed (%d)\r\n", argv[2], argv[3], (int)st);
            return 0;
        }
        hal_sh_print("%s irq %s armed, events = %u\r\n",
                     argv[2], argv[3], (unsigned)s_irq_events);
        return 0;
    }

    if (strcmp(argv[1], "list") == 0) {
        cmd_list();
        return 0;
    }

    const hal_gpio_entry_t *pin = find_pin(argv[1]);
    if (pin == NULL) {
        hal_sh_print( "gpio: '%s' not found\r\n", argv[1]);
        return 0;
    }

    if (argc < 3) {
        int v = hal_gpio_read(pin);
        hal_sh_print( "%s = %d\r\n", argv[1], v);
        return 0;
    }

    if (strcmp(argv[2], "t") == 0) {
        hal_gpio_toggle(pin);
        hal_sh_print( "%s toggled → %d\r\n", argv[1], hal_gpio_read(pin));
        return 0;
    }

    if (argv[2][0] == '0' || argv[2][0] == '1') {
        int level = (argv[2][0] == '1') ? 1 : 0;
        hal_gpio_write(pin, level);
        hal_sh_print( "%s = %d\r\n", argv[1], level);
        return 0;
    }

    hal_sh_print( "gpio: invalid arg '%s' (use 0, 1, or t)\r\n", argv[2]);

    return 0;
}

HAL_SH_EXPORT_CMD(gpio, shell_gpio,
                  "gpio -- list | name [0|1|t] | irq [name mode|off]");
