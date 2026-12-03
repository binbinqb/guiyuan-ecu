/**
 * @file    hal_gpio.c
 * @brief   GPIO HAL 框架层 — gpio_pins 段遍历与运行期读写分发
 * @details 与 letter-shell 同用链接段注册机制：链接器生成 gpio_pins$$Base / gpio_pins$$Limit，
 *          init 遍历段内描述符，为每条目建立运行期缓存：
 *          - onchip 条目（`ops==NULL`）：框架补 `hal_gpio_onchip_ops`，并解析
 *            bind→port/pin 存入 `s_onchip_ctx`；
 *          - 后端条目（PCA9555 / MUX）：直接使用条目自带的 `ops`+`ctx`。
 *          运行期 read/write/toggle 经缓存零 switch 转发到对应后端 ops。
 * @note
 *   - 必须先调 hal_gpio_init()，未初始化时运行期 API 拒绝访问（M1）。
 *   - 缓存容量 128，超出的描述符不注册，read/write 按实际注册数校验（M2）。
 *   - cfg 失败（返回非 HAL_OK）或后端 ops 缺失的条目仍占位缓存（ops=NULL），
 *     read/write 按 NULL 安全 no-op，避免段偏移与缓存下标错位（M3）。
 *   - 只读后端（mux 通道 / PCA9555 输入脚）`ops->write` 为 NULL，写操作静默忽略。
 */

#include "hal_gpio.h"
#include <string.h>

/* ── 引脚中断表（仅配置过中断的引脚占槽）─────────────────────────
 * 描述符在 ROM 里是 const，回调只能存在运行期表中。槽位按 port/pin 匹配，
 * 与描述符段位置解耦：新增/删除引脚不影响已有注册。 */
typedef struct {
    hal_gpio_handle_t      pin;      /**< NULL 表示空槽 */
    hal_gpio_irq_callback_t cb;
    hal_gpio_irq_mode_t    mode;     /**< NONE = 已取消 */
    uint8_t                enabled;  /**< 1 = 中断已使能 */
} gpio_irq_slot_t;

static gpio_irq_slot_t s_irq_slots[HAL_GPIO_IRQ_MAX];

/* ── 链接器自动生成的段边界符号 ── */
#if defined(__CC_ARM) || (defined(__ARMCC_VERSION) && __ARMCC_VERSION >= 6000000)
    extern const unsigned int gpio_pins$$Base;
    extern const unsigned int gpio_pins$$Limit;
    #define GPIO_START  ((const hal_gpio_entry_t *)&gpio_pins$$Base)
    #define GPIO_END    ((const hal_gpio_entry_t *)&gpio_pins$$Limit)
#elif defined(__GNUC__)
    /*
     * GCC/ld: section("gpio_pins") usually becomes an orphan output section
     * named "gpio_pins". GNU ld synthesizes __start_gpio_pins/__stop_gpio_pins
     * for such sections without requiring explicit linker-script edits.
     */
    extern const hal_gpio_entry_t __start_gpio_pins[];
    extern const hal_gpio_entry_t __stop_gpio_pins[];
    #define GPIO_START  (__start_gpio_pins)
    #define GPIO_END    (__stop_gpio_pins)
#elif defined(__ICCARM__)
    #pragma section="gpio_pins"
    #define GPIO_START  ((const hal_gpio_entry_t *)__section_begin("gpio_pins"))
    #define GPIO_END    ((const hal_gpio_entry_t *)__section_end("gpio_pins"))
#else
    #error "unsupported compiler — need $$Base/$$Limit section symbols"
#endif

/* ── 运行期缓存（init 时填好，按段内偏移索引）── */
#define GPIO_CACHE_MAX  (128U)              /* 上限 128 个引脚 */

/* onchip 后端私有数据池：init 解析 bind→port/pin 后填入 */
static hal_gpio_onchip_ctx_t s_onchip_ctx[GPIO_CACHE_MAX];

/* 每条目运行期缓存：ops+ctx 转发目标（onchip 复用 s_onchip_ctx 作 ctx） */
static struct {
    const hal_gpio_ops_t *ops;  /**< 后端方法表；NULL=无效/只读，write no-op */
    const void           *ctx;  /**< 后端私有数据 */
} gpio_cache[GPIO_CACHE_MAX];

static uint16_t s_gpio_count = 0U;          /* 实际注册的引脚数 */
static bool     s_initialized = false;      /* init 完成标志 (M1) */

/**
 * @brief   校验句柄是否有效（段内 + 已注册范围，M2）
 * @param   pin 待校验的 GPIO 句柄
 * @return  true=有效（段内且已注册）；false=无效或越界
 */
static bool is_valid_handle(hal_gpio_handle_t pin)
{
    size_t idx;

    if ((pin == NULL) || (pin < GPIO_START) || (pin >= GPIO_END)) {
        return false;
    }
    idx = (size_t)(pin - GPIO_START);
    return (idx < (size_t)s_gpio_count);
}

/**
 * @brief   GPIO 初始化 — 遍历 gpio_pins 段，逐条建运行期缓存
 * @return  HAL_OK 初始化成功
 * @retval HAL_OK    全部引脚处理完成
 * @retval 其他      平台 init 回调失败时原样上抛
 * @note   幂等：重复调用不重复配置。
 */
hal_status_t hal_gpio_init(void)
{
    size_t idx = 0U;

    if (s_initialized) {
        return HAL_OK;   /* 幂等: 重复调用不重复配置 */
    }

    /* onchip 平台一次性初始化（端口时钟已由启动阶段打开，通常无操作） */
    if (hal_gpio_onchip_init() != HAL_OK) {
        return HAL_ERR_HARDWARE;
    }

    for (const hal_gpio_entry_t *p = GPIO_START; p < GPIO_END; p++) {
        /* 引脚数超过缓存容量, 停止注册 (M2) */
        if (idx >= GPIO_CACHE_MAX) {
            break;
        }

        if (p->backend == HAL_GPIO_BE_ONCHIP) {
            /* onchip：解析 bind→port/pin；失败则占位（ops=NULL, 安全 no-op） */
            uint8_t port = 0U;
            uint8_t pin  = 0U;

            if (hal_gpio_onchip_cfg(p, &port, &pin) == HAL_OK) {
                s_onchip_ctx[idx].port = port;
                s_onchip_ctx[idx].pin  = pin;
                gpio_cache[idx].ops = &hal_gpio_onchip_ops;
                gpio_cache[idx].ctx = &s_onchip_ctx[idx];
            } else {
                gpio_cache[idx].ops = NULL;
                gpio_cache[idx].ctx = NULL;
            }
        } else {
            /* 后端：直接使用条目自带的 ops+ctx；ops 缺失则占位 no-op (M3) */
            if (p->ops != NULL) {
                gpio_cache[idx].ops = p->ops;
                gpio_cache[idx].ctx = p->ctx;
            } else {
                gpio_cache[idx].ops = NULL;
                gpio_cache[idx].ctx = NULL;
            }
        }
        idx++;   /* 每条段内描述符都占一个缓存槽, 保证段偏移↔缓存下标 1:1 */
    }
    s_gpio_count = (uint16_t)idx;
    s_initialized = true;
    return HAL_OK;
}

/**
 * @brief   写引脚电平（经框架层缓存 + 反相后分发到后端）
 * @param   pin   GPIO 句柄（由 EXPORT_GPIO 注册）
 * @param   level 目标电平，非 0 视为高，0 为低
 * @note    未初始化或句柄无效、或只读后端（ops->write=NULL）时静默忽略；
 *          电平按描述符 invt 字段反相后写入。
 */
void hal_gpio_write(hal_gpio_handle_t pin, int level)
{
    size_t idx;
    uint8_t value;

    if (!s_initialized) {
        return;   /* 未初始化拒绝访问 (M1) */
    }
    if (!is_valid_handle(pin)) {
        return;
    }

    idx = (size_t)(pin - GPIO_START);

    /* 只读/无效后端: write 为 NULL, 静默 no-op */
    if ((gpio_cache[idx].ops == NULL) || (gpio_cache[idx].ops->write == NULL)) {
        return;
    }

    /* level 布尔化后再按 invt 反相, 避免脏值异或 (m3) */
    value = (level != 0) ? 1U : 0U;
    if (pin->invt != 0U) {
        value ^= 1U;
    }

    gpio_cache[idx].ops->write(gpio_cache[idx].ctx, value);
}

/**
 * @brief   读引脚电平（查缓存后经后端读回，并按 invt 反相）
 * @param   pin GPIO 句柄
 * @return  0=低电平，1=高电平，-1=无效（未初始化/句柄非法/后端读失败）
 */
int hal_gpio_read(hal_gpio_handle_t pin)
{
    size_t idx;
    int level;

    if (!s_initialized) {
        return -1;   /* 未初始化拒绝访问 (M1) */
    }
    if (!is_valid_handle(pin)) {
        return -1;
    }

    idx = (size_t)(pin - GPIO_START);

    if ((gpio_cache[idx].ops == NULL) || (gpio_cache[idx].ops->read == NULL)) {
        return -1;
    }

    level = gpio_cache[idx].ops->read(gpio_cache[idx].ctx);
    if (level < 0) {
        return -1;
    }

    /* 布尔化后再按 invt 反相, 与 write 对称 (m3) */
    level = (level != 0) ? 1 : 0;
    if (pin->invt != 0U) {
        level ^= 1;
    }
    return level;
}

/**
 * @brief   翻转引脚电平
 * @param   pin GPIO 句柄
 * @note    后端提供原子翻转（toggle）则用之，否则退化为读-写；
 *          只读后端（ops=NULL 或 toggle=NULL 且无 write）整体 no-op。
 */
void hal_gpio_toggle(hal_gpio_handle_t pin)
{
    size_t idx;

    if (!s_initialized) {
        return;
    }
    if (!is_valid_handle(pin)) {
        return;
    }

    idx = (size_t)(pin - GPIO_START);

    if (gpio_cache[idx].ops == NULL) {
        return;
    }

    if (gpio_cache[idx].ops->toggle != NULL) {
        /* 硬件原子翻转: 单次写 PTOR, 无读改写竞态 (M6) */
        gpio_cache[idx].ops->toggle(gpio_cache[idx].ctx);
        return;
    }

    /* 平台无原子翻转时退化为读-写 */
    {
        int cur = hal_gpio_read(pin);
        if (cur >= 0) {
            hal_gpio_write(pin, (cur == 0) ? 1 : 0);
        }
    }
}

/* ================================================================
 * 调试 API
 * ================================================================ */
#ifdef HAL_GPIO_DEBUG

/**
 * @brief   按名称查找 GPIO 描述符（仅 HAL_GPIO_DEBUG）
 * @param   name 引脚名（与 EXPORT_GPIO 注册名一致）
 * @return  命中的描述符指针；未找到返回 NULL
 */
const hal_gpio_entry_t *hal_gpio_find(const char *name)
{
    for (const hal_gpio_entry_t *p = GPIO_START; p < GPIO_END; p++) {
        if (strcmp(p->name, name) == 0) return p;
    }
    return NULL;
}

/**
 * @brief   遍历所有已注册引脚并回调（仅 HAL_GPIO_DEBUG）
 * @param   visitor 访问回调，参数为描述符指针与当前电平
 */
void hal_gpio_foreach(hal_gpio_visitor_t visitor)
{
    if (visitor == NULL) return;
    for (const hal_gpio_entry_t *p = GPIO_START; p < GPIO_END; p++) {
        visitor(p, hal_gpio_read(p));
    }
}

#endif /* HAL_GPIO_DEBUG */

/* ── 引脚中断 ─────────────────────────────────────────────────── */

/**
 * @brief 取句柄对应的片内 port/pin
 * @return HAL_OK 可用；否则该引脚不支持原生中断
 */
static hal_status_t irq_target(hal_gpio_handle_t pin, uint8_t *port, uint8_t *pin_no)
{
    size_t idx;

    if (!is_valid_handle(pin)) {
        return HAL_ERR_PARAM;
    }
    if (pin->backend != HAL_GPIO_BE_ONCHIP) {
        return HAL_ERR_NOT_SUPPORTED;   /* 扩展器/mux 无逐脚原生 IRQ */
    }
    if ((pin->mode < HAL_GPIO_DIN) || (pin->mode > HAL_GPIO_QP0)) {
        return HAL_ERR_NOT_SUPPORTED;
    }
    idx = (size_t)(pin - GPIO_START);
    if (gpio_cache[idx].ops == NULL) {
        return HAL_ERR_NOT_READY;
    }
    *port   = s_onchip_ctx[idx].port;
    *pin_no = s_onchip_ctx[idx].pin;
    return HAL_OK;
}

static gpio_irq_slot_t *irq_find(hal_gpio_handle_t pin)
{
    uint16_t i;

    for (i = 0U; i < HAL_GPIO_IRQ_MAX; i++) {
        if (s_irq_slots[i].pin == pin) {
            return &s_irq_slots[i];
        }
    }
    return NULL;
}

hal_status_t hal_gpio_irq_config(hal_gpio_handle_t pin,
                                 hal_gpio_irq_mode_t mode,
                                 hal_gpio_irq_callback_t callback)
{
    gpio_irq_slot_t *slot;
    uint8_t port;
    uint8_t pin_no;
    uint16_t i;
    hal_status_t st;

    st = irq_target(pin, &port, &pin_no);
    if (st != HAL_OK) {
        return st;
    }
    if ((mode != HAL_GPIO_IRQ_NONE) && (callback == NULL)) {
        return HAL_ERR_PARAM;
    }

    if ((unsigned)mode > (unsigned)HAL_GPIO_IRQ_HIGH) {
        return HAL_ERR_NOT_SUPPORTED;
    }

    slot = irq_find(pin);
    if (slot == NULL) {
        if (mode == HAL_GPIO_IRQ_NONE) {
            return HAL_OK;      /* 本就没配置，取消是空操作 */
        }
        /* 表满属结构配置错误，不静默丢弃 */
        for (i = 0U; i < HAL_GPIO_IRQ_MAX; i++) {
            if (s_irq_slots[i].pin == NULL) {
                slot = &s_irq_slots[i];
                break;
            }
        }
        if (slot == NULL) {
            return HAL_ERR_OVERFLOW;
        }
    }

    /* 先关硬件再改表：避免"表已换、硬件仍按旧模式触发"的窗口 */
    st = hal_gpio_onchip_irq_set(port, pin_no, HAL_GPIO_IRQ_NONE);
    if (st != HAL_OK) {
        return st;
    }
    (void)hal_gpio_onchip_irq_clear(port, pin_no);

    if (mode == HAL_GPIO_IRQ_NONE) {
        slot->pin     = NULL;
        slot->cb      = NULL;
        slot->mode    = HAL_GPIO_IRQ_NONE;
        slot->enabled = 0U;
        return HAL_OK;
    }

    slot->pin     = pin;
    slot->cb      = callback;
    slot->mode    = mode;
    slot->enabled = 0U;      /* 配置后保持关闭，由 enable 显式打开 */
    return HAL_OK;
}

hal_status_t hal_gpio_irq_enable(hal_gpio_handle_t pin)
{
    gpio_irq_slot_t *slot = irq_find(pin);
    uint8_t port;
    uint8_t pin_no;

    if ((slot == NULL) || (slot->mode == HAL_GPIO_IRQ_NONE)) {
        return HAL_ERR_NOT_INIT;
    }
    if (irq_target(pin, &port, &pin_no) != HAL_OK) {
        return HAL_ERR_NOT_SUPPORTED;
    }
    if (slot->enabled != 0U) {
        return HAL_OK;
    }
    /* IRQ 尚未配置到硬件，此时清旧状态；打开边沿检测后不可再清。 */
    if (hal_gpio_onchip_irq_clear(port, pin_no) != HAL_OK) {
        return HAL_ERR_HARDWARE;
    }
    slot->enabled = 1U;
    if (hal_gpio_onchip_irq_set(port, pin_no, slot->mode) != HAL_OK) {
        slot->enabled = 0U;
        return HAL_ERR_HARDWARE;
    }
    return HAL_OK;
}

hal_status_t hal_gpio_irq_disable(hal_gpio_handle_t pin)
{
    gpio_irq_slot_t *slot = irq_find(pin);
    uint8_t port;
    uint8_t pin_no;

    if (slot == NULL) {
        return HAL_ERR_NOT_INIT;
    }
    if (irq_target(pin, &port, &pin_no) != HAL_OK) {
        return HAL_ERR_NOT_SUPPORTED;
    }
    if (hal_gpio_onchip_irq_set(port, pin_no, HAL_GPIO_IRQ_NONE) != HAL_OK) {
        return HAL_ERR_HARDWARE;
    }
    slot->enabled = 0U;
    return hal_gpio_onchip_irq_clear(port, pin_no);
}

hal_status_t hal_gpio_irq_get_pending(hal_gpio_handle_t pin, bool *pending)
{
    uint8_t port;
    uint8_t pin_no;
    hal_status_t st = irq_target(pin, &port, &pin_no);
    const gpio_irq_slot_t *slot;

    if (st != HAL_OK) {
        return st;
    }
    if (pending == NULL) {
        return HAL_ERR_PARAM;
    }
    slot = irq_find(pin);
    if ((slot == NULL) || (slot->enabled == 0U)) {
        return HAL_ERR_NOT_READY;
    }
    *pending = hal_gpio_onchip_irq_pending(port, pin_no);
    return HAL_OK;
}

hal_status_t hal_gpio_irq_clear(hal_gpio_handle_t pin)
{
    uint8_t port;
    uint8_t pin_no;
    hal_status_t st = irq_target(pin, &port, &pin_no);

    if (st != HAL_OK) {
        return st;
    }
    return hal_gpio_onchip_irq_clear(port, pin_no);
}

void hal_gpio_irq_dispatch(uint8_t port, uint32_t pending)
{
    uint16_t i;

    if (pending == 0U) {
        return;
    }
    for (i = 0U; i < HAL_GPIO_IRQ_MAX; i++) {
        gpio_irq_slot_t *slot = &s_irq_slots[i];
        uint8_t slot_port;
        uint8_t slot_pin;

        if ((slot->pin == NULL) || (slot->enabled == 0U)) {
            continue;
        }
        if (irq_target(slot->pin, &slot_port, &slot_pin) != HAL_OK) {
            continue;
        }
        if ((slot_port != port) || ((pending & (1UL << slot_pin)) == 0U)) {
            continue;
        }

        /* 电平条件可能持续成立。先关闭检测，再清本脚标志。 */
        if ((slot->mode == HAL_GPIO_IRQ_LOW) || (slot->mode == HAL_GPIO_IRQ_HIGH)) {
            (void)hal_gpio_onchip_irq_set(port, slot_pin, HAL_GPIO_IRQ_NONE);
            slot->enabled = 0U;
        }
        (void)hal_gpio_onchip_irq_clear(port, slot_pin);
        if (slot->cb != NULL) {
            slot->cb(slot->pin);
        }
    }
}
