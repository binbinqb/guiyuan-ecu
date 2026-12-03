/**
 * @file    hal_gpio_cvm014x.c
 * @brief   CVM014x GPIO 平台实现 — 提供 hal_gpio_onchip_ops 实例（onchip 后端）
 * @details 本层是唯一访问 SDK（PinsDrv / PortReg）的地方：
 *          - bind 字符串解析 "PTD0" → port 3 / pin 0（兼容 "PA5" 与 "PTA5"）
 *          - 端口对象静态绑定 PORTA~E / GPIOA~E，不依赖业务侧 McuType
 *          - 端口时钟由系统启动阶段（Mcu_Init/Clock_Init）打开，本层不重复配置
 *          - 开漏 SDK 未提供 PinsDrv API，用 PortReg_SetPcrOde 集中封装（仅此一处访问寄存器）
 *          - 写/翻转使用 PinsDrv_SetPin/ClearPin/TogglePin（硬件原子 PSOR/PCOR/PTOR），避免读改写竞态（M6）
 * @note    遵守 MISRA C:2012 Required 规则。
 */

#include "hal_gpio.h"
#include "drivers/pins/pins_drv.h"
#include "drivers/cpu/cva/CVM014x.h"
#include "reg/port_reg.h"

#include <stddef.h>

#define HAL_GPIO_PORT_MAX  (5U)   /* PTA~PTE */

/* ================================================================
 * 端口对象表 — 静态绑定, 不依赖 McuType 全局对象
 * ================================================================ */
static PinsDrvType s_port_obj[HAL_GPIO_PORT_MAX];
static uint8_t     s_port_inited[HAL_GPIO_PORT_MAX];

/**
 * @brief   惰性初始化指定端口的 PinsDrv 对象
 * @param   port 端口索引（0~4，对应 PTA~PTE）
 */
static void port_bind(uint8_t port)
{
    static const struct
    {
        PortRegType  *port;   /**< PORT 寄存器基址 */
        GpioRegType  *gpio;   /**< GPIO 寄存器基址 */
    } port_map[HAL_GPIO_PORT_MAX] =
    {
        { PORTA, GPIOA },
        { PORTB, GPIOB },
        { PORTC, GPIOC },
        { PORTD, GPIOD },
        { PORTE, GPIOE },
    };

    if (port < HAL_GPIO_PORT_MAX) {
        if (s_port_inited[port] == 0U) {
            PinsDrv_Init(&s_port_obj[port], port_map[port].port,
                         port_map[port].gpio);
            s_port_inited[port] = 1U;
        }
    }
}

/**
 * @brief   获取端口对象（未初始化则先绑定）
 * @param   port 端口索引（0~4）
 * @return  端口对象指针；越界返回 NULL
 */
static PinsDrvType *port_get(uint8_t port)
{
    if (port < HAL_GPIO_PORT_MAX) {
        port_bind(port);
        return &s_port_obj[port];
    }
    return NULL;
}

/**
 * @brief   解析 bind 字符串为端口/引脚号
 * @param   bind 输入字符串，形如 "PTD0" 或 "PD0"
 * @param[out] port 解析出的端口索引（0~4）
 * @param[out] pin  解析出的引脚号（0~31）
 * @return  true=解析成功；false=格式非法或参数为空
 * @note    仅接受 P[A-E][0-31]；至少一位数字（m1），累加前防溢出（m2）。
 */
static bool parse_bind(const char *bind, uint8_t *port, uint8_t *pin)
{
    const char *p;
    unsigned int n = 0U;
    bool has_digit = false;

    if ((bind == NULL) || (port == NULL) || (pin == NULL)) {
        return false;
    }
    if (bind[0] != 'P') {
        return false;
    }

    p = bind + 1;
    if (*p == 'T') {
        p++;   /* 兼容 "PTA5" 与 "PA5" */
    }
    if ((*p < 'A') || (*p > 'E')) {
        return false;
    }
    *port = (uint8_t)(*p - 'A');
    p++;

    /* 累加前检查溢出: n * 10 + digit 不超 31 (m2) */
    while ((*p >= '0') && (*p <= '9')) {
        unsigned int digit = (unsigned int)(*p - '0');

        if (n > (31U - digit) / 10U) {
            return false;
        }
        n = n * 10U + digit;
        has_digit = true;
        p++;
    }
    if (!has_digit || (*p != '\0')) {
        return false;   /* 至少一位数字 (m1) */
    }

    *pin = (uint8_t)n;
    return true;
}

/**
 * @brief   配置引脚开漏使能（集中封装，仅此一处访问 PCR ODE 位）
 * @param   obj     PinsDrv 对象
 * @param   pin     引脚号
 * @param   enable  非 0 打开开漏，0 关闭
 */
static void set_open_drain(PinsDrvType *obj, uint32_t pin, uint8_t enable)
{
    PortReg_SetPcrOde(obj->port, pin, enable);
}

/**
 * @brief   HAL 模式 → SDK 引脚复用选择
 * @param   m   HAL GPIO 模式
 * @param   afx 复用功能号（复用/模拟输出时生效）
 * @return  SDK 复用选择值
 */
static PinsDrv_MuxType to_pinmux(hal_gpio_mode_t m, uint8_t afx)
{
    if (HAL_GPIO_IS_AF(m) || m == HAL_GPIO_AOUT) {
        return (PinsDrv_MuxType)afx;   /* 复用/模拟输出: 由 alt 指定 */
    }
    if (m == HAL_GPIO_AIN) {
        return PINSDRV_PIN_DISABLED;   /* 模拟输入: 禁用数字功能 */
    }
    return PINSDRV_MUX_AS_GPIO;
}

/**
 * @brief   HAL 模式 → SDK 上下拉选择
 * @param   m HAL GPIO 模式
 * @return  SDK 上下拉模式
 */
static PinsDrv_InternalPullModeType to_pull(hal_gpio_mode_t m)
{
    switch (m) {
    case HAL_GPIO_IPD: case HAL_GPIO_QPD: case HAL_GPIO_QP1:
        return PINSDRV_INTERNAL_PULL_DOWN;
    case HAL_GPIO_IPU: case HAL_GPIO_QPU: case HAL_GPIO_QP0:
        return PINSDRV_INTERNAL_PULL_UP;
    default:
        return PINSDRV_INTERNAL_NO_PULL;
    }
}

/* ================================================================
 * hal_gpio_onchip_ops 实现
 * ================================================================ */
/**
 * @brief   onchip GPIO 平台初始化（端口时钟已由启动阶段打开，此处无操作）
 * @return  HAL_OK
 */
hal_status_t hal_gpio_onchip_init(void)
{
    /* 端口时钟由系统启动阶段打开, 此处无操作 */
    return HAL_OK;
}

/**
 * @brief   配置单个 onchip 引脚（复用/上下拉/开漏/方向/初始电平）
 * @param   e    引脚描述符
 * @param[out] port 解析出的端口索引
 * @param[out] pin  解析出的引脚号
 * @return  HAL_OK 配置成功
 * @retval HAL_ERR_PARAM         描述符为空、bind 非法或端口越界
 * @retval HAL_ERR_NOT_SUPPORTED 模式枚举未覆盖
 */
hal_status_t hal_gpio_onchip_cfg(const hal_gpio_entry_t *e,
                                 uint8_t *port, uint8_t *pin)
{
    PinsDrvType *obj;
    int olvl = -1;

    if ((e == NULL) || (!parse_bind(e->bind, port, pin))) {
        return HAL_ERR_PARAM;
    }

    obj = port_get(*port);
    if (obj == NULL) {
        return HAL_ERR_PARAM;
    }

    /* ── Mux 复用配置 ── */
    PinsDrv_SetMuxModeSel(obj, *pin, to_pinmux(e->mode, e->alt));

    /* ── 上下拉 ── */
    PinsDrv_SetPullSel(obj, *pin, to_pull(e->mode));

    /* ── 开漏/方向/初始电平 ── */
    switch (e->mode) {
    case HAL_GPIO_AIN: case HAL_GPIO_AOUT: case HAL_GPIO_AFIN:
        break;   /* 输入/模拟方向由外设决定 */

    case HAL_GPIO_DIN:
    case HAL_GPIO_IPD: case HAL_GPIO_QPD: case HAL_GPIO_QP1:
    case HAL_GPIO_IPU: case HAL_GPIO_QPU: case HAL_GPIO_QP0:
        set_open_drain(obj, *pin, 0U);     /* 输入模式关开漏 */
        PinsDrv_SetPinDirection(obj, *pin, 0U);   /* 输入 */
        break;

    case HAL_GPIO_PP0: case HAL_GPIO_PP1:
        set_open_drain(obj, *pin, 0U);     /* 推挽: 显式关开漏 (M4) */
        olvl = (e->mode == HAL_GPIO_PP1) ? 1 : 0;
        break;

    case HAL_GPIO_OD0: case HAL_GPIO_OD1:
        set_open_drain(obj, *pin, 1U);     /* 开漏: 显式打开 */
        olvl = (e->mode == HAL_GPIO_OD1) ? 1 : 0;
        break;

    case HAL_GPIO_AFPP:
        set_open_drain(obj, *pin, 0U);     /* 复用推挽: 关开漏 */
        break;

    case HAL_GPIO_AFOD:
        set_open_drain(obj, *pin, 1U);     /* 复用开漏: 打开 */
        break;

    default:
        return HAL_ERR_NOT_SUPPORTED;
    }

    /* 输出模式: 先写安全初始值, 再切方向(避免上电毛刺) */
    if (olvl >= 0) {
        if (e->invt != 0U) {
            olvl ^= 1;
        }
        PinsDrv_WritePin(obj, *pin, (olvl != 0) ? 1U : 0U);
        PinsDrv_SetPinDirection(obj, *pin, 1U);   /* 输出 */
    }

    return HAL_OK;
}

/**
 * @brief   写引脚电平（硬件原子写 PSOR/PCOR，M6）
 * @param   ctx  onchip 后端私有数据（含 port/pin）
 * @param   level 非 0 高，0 低
 */
static void cvm014x_write(const void *ctx, int level)
{
    const hal_gpio_onchip_ctx_t *c = (const hal_gpio_onchip_ctx_t *)ctx;
    PinsDrvType *obj = port_get(c->port);

    if (obj == NULL) {
        return;
    }

    /* 硬件原子操作: 写 PSOR 或 PCOR, 避免读改写竞态 (M6) */
    if (level != 0) {
        PinsDrv_SetPin(obj, c->pin);
    } else {
        PinsDrv_ClearPin(obj, c->pin);
    }
}

/**
 * @brief   读引脚电平
 * @param   ctx  onchip 后端私有数据（含 port/pin）
 * @return  0/1 电平；端口越界返回 -1
 */
static int cvm014x_read(const void *ctx)
{
    const hal_gpio_onchip_ctx_t *c = (const hal_gpio_onchip_ctx_t *)ctx;
    PinsDrvType *obj = port_get(c->port);

    if (obj == NULL) {
        return -1;
    }
    return (PinsDrv_ReadPin(obj, c->pin) != 0U) ? 1 : 0;
}

/**
 * @brief   翻转引脚（硬件原子 PTOR，M6）
 * @param   ctx  onchip 后端私有数据（含 port/pin）
 */
static void cvm014x_toggle(const void *ctx)
{
    const hal_gpio_onchip_ctx_t *c = (const hal_gpio_onchip_ctx_t *)ctx;
    PinsDrvType *obj = port_get(c->port);

    if (obj != NULL) {
        PinsDrv_TogglePin(obj, c->pin);   /* 硬件原子 PTOR (M6) */
    }
}

/* ================================================================
 * onchip 后端实例
 * ================================================================ */
/** onchip 后端 ops 实例 — 框架层对 onchip 条目自动选用，经此表分发到本层实现 */
const hal_gpio_ops_t hal_gpio_onchip_ops = {
    .write  = cvm014x_write,
    .read   = cvm014x_read,
    .toggle = cvm014x_toggle,
};
/* ── 引脚中断 ─────────────────────────────────────────────────── */

/** 端口 IRQ 向量表（每端口独立，非共享） */
static const uint16_t s_port_irqn[HAL_GPIO_PORT_MAX] = {
    (uint16_t)PORTA_IRQn, (uint16_t)PORTB_IRQn, (uint16_t)PORTC_IRQn,
    (uint16_t)PORTD_IRQn, (uint16_t)PORTE_IRQn,
};

/** HAL 触发模式 → SDK 触发配置。NONE 映射到 DISABLED，无独立使能位。 */
static PinsDrv_InterruptConfigType to_pin_int(hal_gpio_irq_mode_t mode)
{
    switch (mode) {
    case HAL_GPIO_IRQ_RISING:  return PINSDRV_INT_RISING_EDGE;
    case HAL_GPIO_IRQ_FALLING: return PINSDRV_INT_FALLING_EDGE;
    case HAL_GPIO_IRQ_EITHER:  return PINSDRV_INT_EITHER_EDGE;
    case HAL_GPIO_IRQ_LOW:     return PINSDRV_INT_LOGIC_ZERO;
    case HAL_GPIO_IRQ_HIGH:    return PINSDRV_INT_LOGIC_ONE;
    case HAL_GPIO_IRQ_NONE:
    default:                   return PINSDRV_DMA_INT_DISABLED;
    }
}

hal_status_t hal_gpio_onchip_irq_set(uint8_t port, uint8_t pin,
                                     hal_gpio_irq_mode_t mode)
{
    PinsDrvType *obj;

    if ((port >= HAL_GPIO_PORT_MAX) || (pin > 31U)) {
        return HAL_ERR_PARAM;
    }
    if (s_port_inited[port] == 0U) {
        return HAL_ERR_NOT_READY;
    }

    obj = &s_port_obj[port];
    PinsDrv_SetPinIntSel(obj, pin, to_pin_int(mode));

    /* NVIC 只开一次：关闭某脚中断不等于关整个端口的向量，
     * 同端口其他引脚可能仍在用。 */
    if (mode != HAL_GPIO_IRQ_NONE) {
        NVIC_EnableIRQ((IRQn_Type)s_port_irqn[port]);
    }
    return HAL_OK;
}

hal_status_t hal_gpio_onchip_irq_clear(uint8_t port, uint8_t pin)
{
    if ((port >= HAL_GPIO_PORT_MAX) || (pin > 31U)) {
        return HAL_ERR_PARAM;
    }
    if (s_port_inited[port] == 0U) {
        return HAL_ERR_NOT_READY;
    }
    /* 单引脚 W1C：不用 ClearPortIntFlagCmd，避免清掉别人的 pending */
    PinsDrv_ClearPinIntFlagCmd(&s_port_obj[port], pin);
    return HAL_OK;
}

bool hal_gpio_onchip_irq_pending(uint8_t port, uint8_t pin)
{
    return (PinsDrv_GetPortIntFlag(&s_port_obj[port]) & (1UL << pin)) != 0U;
}

/* 5 个端口向量各自独立。ISR 只读位图并交给框架分发，
 * 未注册位既不分发也不清除。 */
void PORTA_Handler(void)
{
    if (s_port_inited[0] != 0U) {
        hal_gpio_irq_dispatch(0U, PinsDrv_GetPortIntFlag(&s_port_obj[0]));
    }
}

void PORTB_Handler(void)
{
    if (s_port_inited[1] != 0U) {
        hal_gpio_irq_dispatch(1U, PinsDrv_GetPortIntFlag(&s_port_obj[1]));
    }
}

void PORTC_Handler(void)
{
    if (s_port_inited[2] != 0U) {
        hal_gpio_irq_dispatch(2U, PinsDrv_GetPortIntFlag(&s_port_obj[2]));
    }
}

void PORTD_Handler(void)
{
    if (s_port_inited[3] != 0U) {
        hal_gpio_irq_dispatch(3U, PinsDrv_GetPortIntFlag(&s_port_obj[3]));
    }
}

void PORTE_Handler(void)
{
    if (s_port_inited[4] != 0U) {
        hal_gpio_irq_dispatch(4U, PinsDrv_GetPortIntFlag(&s_port_obj[4]));
    }
}
