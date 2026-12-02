/**
 * @file    hal_comm.h
 * @brief   HAL 库公共层 —— 全 HAL 唯一真源（single source of truth）
 * @details 本头文件是整个 HAL 库的"宪法"，不实现任何外设，只定义所有模块
 *          共享的类型、状态码、错误处理契约、实例基类与工具宏。
 *
 * @section HAL_COMM_CONTENT 内容构成
 * | 块 | 内容 | 用途 |
 * |----|------|------|
 * | ① 基础类型入口   | `stdint.h` / `stdbool.h` / `stddef.h` | 统一头文件入口 |
 * | ② 库版本         | `HAL_VERSION_*` | 接口冻结的版本依据 |
 * | ③ 统一状态码     | `hal_status_t` | 全模块唯一返回值类型 |
 * | ④ 统一错误上下文 | `hal_err_t` | 定位"哪个实例/阶段/参数" |
 * | ⑤ 错误处理契约   | `HAL_ASSERT` / `HAL_ERROR_HANDLER` | 三级错误策略落点 |
 * | ⑥ 实例基类       | `hal_obj_t` | 各对象结构体首成员 |
 * | ⑦ 通用工具宏     | `HAL_ARRAY_SIZE` 等 | 消除重复样板 |
 *
 * @section HAL_COMM_RULE 两条铁律
 *   - **零依赖**：本头是依赖图最底层，禁止 include 任何 SDK 头、任何 `hal_xxx.h`；
 *     所有模块头 `hal_*.h` 反而必须第一行 `#include "hal_comm.h"`。依赖方向只能单向向上。
 *   - **纯定义无状态**：只放类型和宏，不定义全局变量、不做初始化。
 *
 * @section HAL_COMM_LAYERS 分层边界与例外登记（2026-09-22 冻结）
 * **`Src/hal/include/` 内并非全是 HAL 接口**，按层归属登记如下，勿再混为一谈：
 * | 层 | 头文件 | 说明 |
 * |----|--------|------|
 * | L0 物理资源池 | `cfg_adc.h` / `cfg_gpio.h` / `cfg_*_chip.h`（位于 `Src/cfg/`） | 纯数据表、零逻辑；"一条表项换掉 MCU 后还成不成立" 的判据归属此层 |
 * | **L1 绑定层** | **`ain.h` / `din.h`（本目录）** | 业务信号 → 物理通路的绑定与采集。`ain_cfg_t` 自带 `gain/scale/unit` 业务字段；文件头自述"本层 = 绑定层 + 采集实现"，实现见 `hal/ain/` `hal/din/` |
 * | L0' HAL 接口 | 本目录其余 `hal_*.h` | 零 SDK 依赖的外设接口；实现在 `hal_*_cvm014x.c` |
 *
 * @warning `ain.h` / `din.h` 是 **L1 绑定层**，**不是外设驱动**。它们 include 了 L0' 的
 *          `hal_adc.h` / `hal_gpio.h`（方向正确：L1 → L0'），但请勿当作"又一个 HAL 驱动"
 *          去复用或扩写。二者刻意不取 `hal_` 前缀即为示区别。
 *          **目录归属暂留 `hal/include/`**（2026-09-22 决策），待后续"建立 `Src/bind/` +
 *          `Src/srv/` 并补 `din_cmd.c`"时**连实现一起**迁移 —— 只搬头文件会造成
 *          "头在 bind、实现在 hal" 的更坏分层。因引用点均为裸文件名、走搜索路径，
 *          迁移对源码零改动，故延后不增加成本。
 *
 * @note   本文件为纯头文件形态（零 `.c`），断言/错误分发等需函数体的能力由应用层
 *         通过 `#define` 覆盖，或后续按需抽取 `hal_comm.c`。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_comm
 */
#ifndef HAL_COMM_H
#define HAL_COMM_H

/* ── ① 基础类型入口 ─────────────────────────────────────────────── */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup hal_comm HAL 公共层
 * @brief 全 HAL 共享的类型、状态码、错误处理契约、实例基类
 * @{
 */

/* ── ② 库版本 ─────────────────────────────────────────────────── */
/** @brief HAL 库主版本号（接口不兼容变更时 +1） */
#define HAL_VERSION_MAJOR   (1U)
/** @brief HAL 库次版本号（向后兼容新增接口时 +1） */
#define HAL_VERSION_MINOR   (0U)
/** @brief HAL 库补丁版本号（缺陷修复时 +1） */
#define HAL_VERSION_PATCH   (0U)
/** @brief HAL 库版本字符串（人可读，如 "1.0.0"） */
#define HAL_VERSION_STR     "1.0.0"

/* ── ③ 统一状态码 ──────────────────────────────────────────────── */
/**
 * @brief HAL 统一状态码（全模块唯一返回值类型）
 *
 * @details 编码约定：
 *          - `HAL_OK == 0` 表示成功；
 *          - 负值表示错误，`if (rc < 0)` 可快速判断失败；
 *          - **通用错误码**（-1 ~ -10）所有模块共享语义；
 *          - **模块特有错误码**从 -100 起按段分配，段宽 100，前缀 `HAL_ERR_<模块>_`。
 *
 * @note    MISRA C:2012 Rule 10.1 对负值枚举成员有保留意见，本工程显式采用负值枚举
 *          （延续 i2c/can/spi 既有惯例），属可辩护的行业惯例；成员均带显式赋值，
 *          不依赖编译器默认编号。
 */
typedef enum {
    HAL_OK = 0,                 /**< 成功 */

    /* ── 通用错误码（所有模块共享语义，-1 ~ -10）── */
    HAL_ERR_PARAM         = -1, /**< 参数非法（编程 bug，开发期应被断言捕获） */
    HAL_ERR_NOT_INIT      = -2, /**< 未初始化 */
    HAL_ERR_BUSY          = -3, /**< 资源忙 / 事务进行中 */
    HAL_ERR_TIMEOUT       = -4, /**< 超时 */
    HAL_ERR_NOT_SUPPORTED = -5, /**< 不支持的操作 */
    HAL_ERR_NOT_READY     = -6, /**< 未就绪（等外部条件，如 CAN 未启动） */
    HAL_ERR_OVERFLOW      = -7, /**< 溢出（队列/FIFO） */
    HAL_ERR_NO_DATA       = -8, /**< 无数据（正常查询结果，非错误） */
    HAL_ERR_HARDWARE      = -9, /**< 硬件故障（不可恢复） */
    HAL_ERR_ALREADY_INIT  = -10, /**< 重复初始化 */

    /* ── 模块特有错误码（前缀命名，-100 起每模块一段，段宽 100）── */

    /* I2C：-100 */
    HAL_ERR_I2C_NACK         = -100, /**< I2C 从设备 NACK */
    HAL_ERR_I2C_ARBITR       = -101, /**< I2C 总线仲裁丢失 */

    /* CAN：-200 */
    HAL_ERR_CAN_BUS_OFF      = -200, /**< CAN 总线关闭（致命，可自动恢复） */
    HAL_ERR_CAN_TX_FULL      = -201, /**< CAN 发送邮箱满 */
    HAL_ERR_CAN_RX_OVERFLOW  = -202, /**< CAN 接收队列溢出（丢旧保新） */

    /* DFlash：-300 */
    HAL_ERR_DFLASH_ALIGN     = -300, /**< DFlash 地址/长度未对齐 */
    HAL_ERR_DFLASH_VERIFY    = -301, /**< DFlash 回读校验失败 */
    HAL_ERR_DFLASH_ERASE     = -302, /**< DFlash 擦除失败 */

    /* UART：-400 */
    HAL_ERR_UART_FRAME       = -400, /**< UART 帧错误 */
    HAL_ERR_UART_PARITY      = -401, /**< UART 奇偶校验错误 */
    HAL_ERR_UART_OVERRUN     = -402, /**< UART 接收溢出 */
    HAL_ERR_UART_BREAK       = -403, /**< UART LIN break 检测 */

    /* SPI：-500 */
    HAL_ERR_SPI_RX_OVERFLOW  = -500, /**< SPI 接收溢出 */
    HAL_ERR_SPI_MODE_FAULT   = -501, /**< SPI 模式错误（从机 SOUT 冲突等） */

    /* ADC：-600 */
    HAL_ERR_ADC_CH_INVALID   = -600, /**< ADC 通道号非法 */
    HAL_ERR_ADC_CONV_TIMEOUT = -601, /**< ADC 转换超时（触发链路异常） */

    /* PWM：-700 */
    HAL_ERR_PWM_FREQ_INVALID = -700, /**< PWM 频率非法 */
    HAL_ERR_PWM_DUTY_INVALID = -701, /**< PWM 占空比非法（越界/勘误区间） */

    /* CLOCK：-800 */
    HAL_ERR_CLOCK_PLL_LOCK_FAIL = -800, /**< PLL 锁相失败（致命） */
    HAL_ERR_CLOCK_SRC_INVALID   = -801, /**< 时钟源非法 */

    /* CMU：-900 */
    HAL_ERR_CMU_CLOCK_LOST   = -900, /**< 时钟失锁（致命） */

    /* WDG：-1000 */
    HAL_ERR_WDG_REFRESH_FAIL = -1000, /**< 看门狗喂狗失败（致命） */

    /* 后续模块续接（-1100 起） */
} hal_status_t;

/* ── ④ 统一错误上下文 ──────────────────────────────────────────── */
/**
 * @brief HAL 统一错误上下文
 * @details 解决"光秃秃一个错误码无法定位问题"的缺陷，记录错误发生时的
 *          实例号与附加信息。
 */
typedef struct {
    hal_status_t code;          /**< 错误码 */
    uint8_t      instance;      /**< 哪个实例（0/1/2…） */
    uint16_t     extra;         /**< 附加信息（表下标 / 阶段 / 参数） */
} hal_err_t;

/* ── ⑤ 错误处理契约（三级策略钩子，应用层可覆盖）───────────────── */
/**
 * @brief 断言钩子（P0 编程错误落点）
 * @details 默认实现保留表达式求值但不断言；应用层可在包含本头之前
 *          `#define HAL_ASSERT` 覆盖为真正的断言（如 `assert`）。
 */
#ifndef HAL_ASSERT
#define HAL_ASSERT(cond)        do { (void)(cond); } while (0)
#endif

/**
 * @brief 错误分发钩子（P2 致命错误落点）
 * @param status 错误码 @ref hal_status_t
 * @param err    错误上下文 @ref hal_err_t
 * @details 默认实现为空；车规 BCM 建议应用层覆盖为触发复位
 *          （如 `NVIC_SystemReset`）或进入安全态。本头零 SDK 依赖，
 *          故复位动作须由应用层注入。
 */
#ifndef HAL_ERROR_HANDLER
#define HAL_ERROR_HANDLER(status, err) do { (void)(status); (void)(err); } while (0)
#endif

/* ── ⑥ 实例基类 ───────────────────────────────────────────────── */
/**
 * @brief HAL 对象基类
 * @details 所有对象结构体（@ref hal_i2c_t 等）的**第一个成员**必须是它，
 *          框架层据此用 `(hal_obj_t *)obj` 统一遍历/诊断/复位所有实例。
 *
 * @note   首两字段顺序冻结：对象结构体固定为
 *          `{ hal_obj_t obj; const hal_xxx_ops_t *ops; 私有字段… }`。
 */
typedef struct {
    const char *name;           /**< 实例名（调试/日志用） */
    uint8_t     instance;       /**< 硬件实例号 */
} hal_obj_t;

/* ── ⑦ 通用工具宏 ─────────────────────────────────────────────── */
/** @brief 数组元素个数 */
#define HAL_ARRAY_SIZE(a)       (sizeof(a) / sizeof((a)[0]))
/** @brief 显式标记未使用变量，抑制告警 */
#define HAL_UNUSED(x)           ((void)(x))
/** @brief 取较小值 */
#define HAL_MIN(a, b)           ((a) < (b) ? (a) : (b))
/** @brief 取较大值 */
#define HAL_MAX(a, b)           ((a) > (b) ? (a) : (b))

/** @} */ /* end of defgroup hal_comm */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMM_H */
