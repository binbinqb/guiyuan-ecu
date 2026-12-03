/**
 * @file    hal_gpio.h
 * @brief   GPIO HAL 接口层 —— 句柄式引脚访问（平台无关签名）
 * @details 本模块是 HAL 中唯一采用「ROM 描述符 + 句柄」模型的模块。
 *          引脚通过 `EXPORT_GPIO` 宏「声明即注册」进 `gpio_pins` 链接段；
 *          框架层 `hal_gpio.c` 在 init 时遍历段、为每条目建立运行期缓存
 *          （onchip 解析 bind→port/pin，后端持有 ops+ctx），运行期
 *          `hal_gpio_read/write/toggle` 经缓存分发到对应后端。
 *
 *          后端统一模型（2026-09-03 引入）：每条目自带
 *          `const hal_gpio_ops_t *ops` + `const void *ctx`，框架零 switch 转发。
 *          onchip 条目 `ops==NULL`，由框架在 init 时补 `hal_gpio_onchip_ops` 并
 *          解析 bind；PCA9555 / CD4067 / RS2260 等扩展芯片通过自有导出宏
 *          （`EXPORT_GPIO_PCA` / `EXPORT_GPIO_CD4067` / `EXPORT_GPIO_RS2260`）
 *          把单脚/通道注册成普通 `hal_gpio_handle_t`，应用层写法完全无感。
 *
 * @section HAL_GPIO_CONTRACT 状态码契约
 *          - `hal_gpio_init()` 返回 @ref hal_status_t：成功 `HAL_OK`，失败返回
 *            具体错误码（参数非法 / 平台不支持等）；
 *          - `hal_gpio_read()` 返回 `int`：电平 `0`/`1`，句柄非法或未初始化
 *            返回 `-1`（查询失败语义，非错误码）；
 *          - `hal_gpio_write()` / `hal_gpio_toggle()` 无失败语义，保持 `void`。
 *
 * @note   使用前必须先调用 `hal_gpio_init()`，未初始化时 read 返回 -1、
 *          write/toggle 静默拒绝。只读后端（mux 通道 / PCA9555 输入脚）的
 *          `ops->write` 为 NULL，write/toggle 自动 no-op。
 *
 * @author  CVM014x BCM 项目
 * @version 2.0.0
 *
 * @ingroup hal_gpio
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "hal_comm.h"

/**
 * @defgroup hal_gpio GPIO HAL 接口层
 * @brief 句柄式 GPIO 访问
 * @{
 */

/* ── GPIO 模式枚举（平台无关）──────────────────────────────────── */
/**
 * @brief GPIO 模式（平台无关语义）
 * @details 按功能划分为输入 / 输出 / 复用 / 模拟四大类，供 @ref HAL_GPIO_IS_INPUT
 *          等宏快速归类。具体电气属性（上下拉、推挽/开漏）由平台层解释。
 */
typedef enum {
    HAL_GPIO_AIN,       /**< 模拟输入 */
    HAL_GPIO_DIN,       /**< 数字输入（浮空） */
    HAL_GPIO_IPD,       /**< 数字输入 + 下拉（无毛刺） */
    HAL_GPIO_QPD,       /**< 数字输入 + 快速下拉 */
    HAL_GPIO_QP1,       /**< 数字输入 + 快速下拉 + 上电默认 1 */
    HAL_GPIO_IPU,       /**< 数字输入 + 上拉（无毛刺） */
    HAL_GPIO_QPU,       /**< 数字输入 + 快速上拉 */
    HAL_GPIO_QP0,       /**< 数字输入 + 快速上拉 + 上电默认 0 */
    HAL_GPIO_PP0,       /**< 推挽输出，初始 0 */
    HAL_GPIO_PP1,       /**< 推挽输出，初始 1 */
    HAL_GPIO_OD0,       /**< 开漏输出，初始 0 */
    HAL_GPIO_OD1,       /**< 开漏输出，初始 1 */
    HAL_GPIO_AFIN,      /**< 复用输入 */
    HAL_GPIO_AFPP,      /**< 复用推挽输出 */
    HAL_GPIO_AFOD,      /**< 复用开漏输出 */
    HAL_GPIO_AOUT,      /**< 模拟输出 */
    HAL_GPIO_MODE_COUNT /**< 模式总数（哨兵） */
} hal_gpio_mode_t;

/** @brief 是否为输入类模式（数字/模拟输入） */
#define HAL_GPIO_IS_INPUT(m)  ((m) <  HAL_GPIO_PP0)
/** @brief 是否为输出类模式（推挽/开漏） */
#define HAL_GPIO_IS_OUTPUT(m) ((m) >= HAL_GPIO_PP0 && (m) < HAL_GPIO_AFIN)
/** @brief 是否为复用类模式（复用输入/推挽/开漏） */
#define HAL_GPIO_IS_AF(m)     ((m) >= HAL_GPIO_AFIN && (m) <= HAL_GPIO_AFOD)

/* ── 后端类型 ─────────────────────────────────────────────────── */
/**
 * @brief GPIO 后端类型（框架据此决定 init 时的缓存填充方式）
 * @details onchip 条目 `ops==NULL`，框架补 `hal_gpio_onchip_ops` 并解析 bind；
 *          其余后端条目自带 `ops`+`ctx`，框架直接使用。
 */
typedef enum {
    HAL_GPIO_BE_ONCHIP  = 0,  /**< 片内引脚: bind 解析成 port/pin */
    HAL_GPIO_BE_PCA9555,      /**< I2C 扩展脚: 每脚是真·独立 GPIO */
    HAL_GPIO_BE_MUX,          /**< 模拟 mux 通道: 选通后读 com, 只读 GPIO */
} hal_gpio_backend_t;

/* ── 统一后端方法表（全部 ctx 化, 框架零 switch 转发）──────────── */
/**
 * @brief GPIO 后端操作表（每种后端提供一份实例）
 * @details 方法表由对应后端实现（onchip 见 hal_gpio_cvm014x.c，扩展芯片见各自驱动）：
 *          - `read` 必填，返回 0/1 电平，失败返回 -1；
 *          - `write` 可空：只读后端（mux 通道 / PCA9555 输入脚）置 NULL，
 *            框架调用时自动 no-op；
 *          - `toggle` 可空：为 NULL 时框架退化为读-写。
 */
typedef struct {
    void (*write) (const void *ctx, int level);  /**< 写电平; 只读后端置 NULL */
    int  (*read)  (const void *ctx);             /**< 读电平, 失败返回 -1; 必填 */
    void (*toggle)(const void *ctx);             /**< 原子翻转, 可为 NULL(框架读-写退化) */
} hal_gpio_ops_t;

/* ── onchip 后端私有数据(由框架在 init 时填 port/pin)──────────── */
/**
 * @brief onchip 后端私有数据
 * @details 框架 init 解析 bind→port/pin 后填入，onchip ops 通过 ctx 取回。
 */
typedef struct {
    uint8_t port;  /**< 端口索引（0~4 = PTA~PTE） */
    uint8_t pin;   /**< 引脚号（0~31） */
} hal_gpio_onchip_ctx_t;

/* ── mux 通道后端私有数据(COM 接数字 GPIO 时才注册通道 GPIO)───── */
/**
 * @brief mux 通道 GPIO 后端私有数据
 * @details `chip` 指向 cd4067_t / rs2260_t 实例；`channel` 为选通通道号。
 *          仅当 mux 的 COM 接数字 GPIO 输入时，才用 @ref EXPORT_GPIO_CD4067
 *          / @ref EXPORT_GPIO_RS2260 把通道注册成只读 GPIO；COM 接 ADC 时不注册，
 *          由 ADC 层经 `cd4067_select()` 等设备 API 采样。
 */
typedef struct {
    const void *chip;     /**< 指向 cd4067_t / rs2260_t 实例 */
    uint8_t     channel;  /**< 选通通道号 */
} hal_gpio_mux_ctx_t;

/* ── 声明即注册宏 ──────────────────────────────────────────────── */
/** @internal 字符串化辅助（一级展开） */
#define _HAL_GPIO_STR(x) #x
/** @brief 字符串化辅助（二级展开，先展开实参再字符串化） */
#define HAL_GPIO_STR(x)  _HAL_GPIO_STR(x)

/**
 * @brief 声明并注册一个 onchip GPIO 引脚描述符（写入 gpio_pins 段）
 * @param name     引脚符号名（生成 `gpio_<name>` 符号）
 * @param mode     引脚模式 @ref hal_gpio_mode_t
 * @param bind     引脚绑定串，如 "PTA2"
 * @param alt_func 复用功能号
 * @note  后端字段（backend/ops/ctx）自动设为 onchip 默认值，调用方无感。
 */
#if defined(__ICCARM__)
#define EXPORT_GPIO(name, mode, bind, alt_func)             \
    __root const hal_gpio_entry_t gpio_##name @ "gpio_pins" = { \
        HAL_GPIO_STR(bind), mode, alt_func, 0, 0, #name,    \
        HAL_GPIO_BE_ONCHIP, NULL, NULL                       \
    }
#else
#define EXPORT_GPIO(name, mode, bind, alt_func)             \
    const hal_gpio_entry_t gpio_##name                      \
    __attribute__((used, section("gpio_pins"))) = {         \
        HAL_GPIO_STR(bind), mode, alt_func, 0, 0, #name,    \
        HAL_GPIO_BE_ONCHIP, NULL, NULL                       \
    }
#endif

/**
 * @brief 声明并注册一个 onchip GPIO 引脚描述符（带平台扩展标志）
 * @param name     引脚符号名
 * @param mode     引脚模式
 * @param bind     引脚绑定串
 * @param alt_func 复用功能号
 * @param xcfg_val 平台扩展标志
 */
#if defined(__ICCARM__)
#define EXPORT_GPIO_X(name, mode, bind, alt_func, xcfg_val) \
    __root const hal_gpio_entry_t gpio_##name @ "gpio_pins" = { \
        HAL_GPIO_STR(bind), mode, alt_func, 0, xcfg_val, #name, \
        HAL_GPIO_BE_ONCHIP, NULL, NULL                       \
    }
#else
#define EXPORT_GPIO_X(name, mode, bind, alt_func, xcfg_val) \
    const hal_gpio_entry_t gpio_##name                      \
    __attribute__((used, section("gpio_pins"))) = {         \
        HAL_GPIO_STR(bind), mode, alt_func, 0, xcfg_val, #name, \
        HAL_GPIO_BE_ONCHIP, NULL, NULL                       \
    }
#endif

/* ── ROM 描述符（放入 gpio_pins 段）────────────────────────────── */
/**
 * @brief GPIO 引脚 ROM 描述符
 * @details 每条描述符对应一个引脚/通道，由 @ref EXPORT_GPIO 等宏写入
 *          `gpio_pins` 链接段。框架层 init 时遍历段、逐条建立运行期缓存。
 */
typedef struct {
    const char           *bind;      /**< 引脚绑定串，如 "PTA2"；后端型可置 "" */
    hal_gpio_mode_t       mode;      /**< 引脚模式 @ref hal_gpio_mode_t */
    uint8_t               alt;       /**< 复用功能号（AFIN/AFPP/AFOD 有效） */
    uint8_t               invt;      /**< 逻辑反相：1 = 写/读电平取反 */
    uint16_t              xcfg;      /**< 平台私有扩展，他平台填 0 */
    const char           *name;      /**< 引脚逻辑名，如 "LED_RED" */
    hal_gpio_backend_t    backend;   /**< 后端类型（框架 init 时区分） */
    const hal_gpio_ops_t *ops;       /**< 后端方法表；onchip=NULL(框架补) */
    const void           *ctx;       /**< 后端私有数据；onchip=NULL */
} hal_gpio_entry_t;

/* ── onchip 平台后端（框架对 onchip 条目自动选用，应用层无感）──── */
/** @brief onchip 后端方法表实例（由 hal_gpio_cvm014x.c 定义） */
extern const hal_gpio_ops_t  hal_gpio_onchip_ops;
/** @brief onchip 平台初始化（端口时钟已由启动阶段打开，此处通常无操作） */
hal_status_t hal_gpio_onchip_init(void);
/** @brief onchip 单脚配置：解析 bind→port/pin（由 hal_gpio_cvm014x.c 定义） */
hal_status_t hal_gpio_onchip_cfg(const hal_gpio_entry_t *e,
                                 uint8_t *port, uint8_t *pin);

/* ── 统一句柄类型 ─────────────────────────────────────────────── */
/**
 * @brief GPIO 句柄（跨平台）
 * @details 即指向 ROM 段内描述符的指针，`&gpio_XXX` 即得句柄。
 */
typedef const hal_gpio_entry_t *hal_gpio_handle_t;

/* ── 运行期 API（句柄 = &gpio_XXX，平台无关签名）───────────────── */
/**
 * @brief 初始化 GPIO：遍历 gpio_pins 段，逐条建运行期缓存
 * @return @ref hal_status_t ：HAL_OK 成功；否则返回具体错误码
 * @note  幂等：重复调用不重复配置。
 */
hal_status_t hal_gpio_init(void);

/**
 * @brief 写引脚电平
 * @param[in] pin   引脚句柄
 * @param[in] level 目标电平（0 / 非 0）
 * @note  未初始化或句柄非法、或只读后端时静默拒绝。
 */
void hal_gpio_write(hal_gpio_handle_t pin, int level);

/**
 * @brief 读引脚电平
 * @param[in] pin 引脚句柄
 * @return 电平 0 / 1；句柄非法或未初始化返回 -1
 */
int  hal_gpio_read(hal_gpio_handle_t pin);

/**
 * @brief 翻转引脚电平
 * @param[in] pin 引脚句柄
 * @note  后端有原子翻转则用之，否则框架层退化为读-写；只读后端 no-op。
 */
void hal_gpio_toggle(hal_gpio_handle_t pin);

/* ── 引脚中断 ─────────────────────────────────────────────────── */
/**
 * @brief 中断触发模式（**物理电气**语义，不套用 invt 反相）
 * @details 业务上的"激活/释放"由上层结合 invt 自行解释，HAL 只表达引脚上
 *          实际发生的电学事件。
 */
typedef enum {
    HAL_GPIO_IRQ_NONE = 0,   /**< 关闭中断 */
    HAL_GPIO_IRQ_RISING,     /**< 上升沿 */
    HAL_GPIO_IRQ_FALLING,    /**< 下降沿 */
    HAL_GPIO_IRQ_EITHER,     /**< 双边沿 */
    HAL_GPIO_IRQ_LOW,        /**< 低电平（条件持续满足会反复触发） */
    HAL_GPIO_IRQ_HIGH        /**< 高电平（同上） */
} hal_gpio_irq_mode_t;

/**
 * @brief 中断回调，运行在 ISR 上下文
 * @param pin 触发的引脚句柄
 * @warning 不得在回调内调用阻塞接口、printf、I²C 或延时。
 */
typedef void (*hal_gpio_irq_callback_t)(hal_gpio_handle_t pin);

/** IRQ 表容量：仅配置了中断的引脚占槽 */
#ifndef HAL_GPIO_IRQ_MAX
#define HAL_GPIO_IRQ_MAX  (16U)
#endif

/**
 * @brief 配置引脚中断（配置后仍保持关闭，需显式 enable）
 * @param[in] pin      已就绪的片内 GPIO 句柄
 * @param[in] mode     触发模式；NONE 表示取消配置并清除回调
 * @param[in] callback 回调；mode 非 NONE 时不得为 NULL
 * @retval HAL_OK           配置完成
 * @retval HAL_ERR_PARAM    句柄非法或参数缺失
 * @retval HAL_ERR_NOT_READY 引脚未就绪
 * @retval HAL_ERR_NOT_SUPPORTED 非片内引脚（AIN/AF/外部扩展器）
 * @retval HAL_ERR_OVERFLOW IRQ 表已满
 * @note  与回调注册相关的表更新须在中断关闭或等效同步条件下进行。
 */
hal_status_t hal_gpio_irq_config(hal_gpio_handle_t pin,
                                 hal_gpio_irq_mode_t mode,
                                 hal_gpio_irq_callback_t callback);

/** @brief 使能已配置的引脚中断；未配置返回 @ref HAL_ERR_NOT_INIT */
hal_status_t hal_gpio_irq_enable(hal_gpio_handle_t pin);

/** @brief 关闭引脚中断（保留回调与模式，可再次使能） */
hal_status_t hal_gpio_irq_disable(hal_gpio_handle_t pin);

/** @brief 查询已使能引脚的硬件 pending，保持标志供 ISR 使用。
 *  @retval HAL_ERR_NOT_READY 引脚中断未使能
 *  @note  用于 STOP 交接时须保持中断屏蔽。 */
hal_status_t hal_gpio_irq_get_pending(hal_gpio_handle_t pin, bool *pending);

/** @brief 清除该引脚的 pending 标志（W1C，只清本位） */
hal_status_t hal_gpio_irq_clear(hal_gpio_handle_t pin);

/**
 * @brief 平台 ISR 分发入口
 * @param[in] port    端口索引（0~4 = PTA~PTE）
 * @param[in] pending 该端口的 pending 位图
 * @note  只对已注册且已使能的位分发并清除；未注册位既不分发也不清除，
 *        避免掩盖其他模块拥有的中断。
 */
void hal_gpio_irq_dispatch(uint8_t port, uint32_t pending);

/* ── 平台后端：中断配置(由 hal_gpio_cvm014x.c 实现) ───────────── */
/** @brief 设置引脚触发模式；mode=NONE 时关闭 */
hal_status_t hal_gpio_onchip_irq_set(uint8_t port, uint8_t pin,
                                     hal_gpio_irq_mode_t mode);
/** @brief 清除引脚 pending(W1C) */
hal_status_t hal_gpio_onchip_irq_clear(uint8_t port, uint8_t pin);

/** @brief 读取单个引脚的硬件 pending。 */
bool hal_gpio_onchip_irq_pending(uint8_t port, uint8_t pin);

/* ── 调试 API ─────────────────────────────────────────────────── */
#ifdef HAL_GPIO_DEBUG
/**
 * @brief 按名称查找引脚句柄
 * @param[in] name 引脚逻辑名
 * @return 找到返回句柄，否则返回 NULL
 */
hal_gpio_handle_t hal_gpio_find(const char *name);

/**
 * @brief 引脚遍历访问器
 * @param e   引脚句柄
 * @param val 当前电平
 */
typedef void (*hal_gpio_visitor_t)(hal_gpio_handle_t e, int val);

/**
 * @brief 遍历所有引脚并回调访问器
 * @param[in] visitor 访问器回调
 */
void hal_gpio_foreach(hal_gpio_visitor_t visitor);
#endif

/** @} */ /* end of defgroup hal_gpio */

#endif /* HAL_GPIO_H */
