/**
 * @file    hal_clock.h
 * @brief   外设时钟管理公共接口（平台无关）
 *
 * @details 职责边界（量产约定，详见 doc/CVM014x_时钟HAL_量产方案.md）：
 *
 *          SystemInit()（startup 调用）—— 系统时钟树独占：
 *            SOSC 启动 / PLL 配置与锁定 / clk_sys 源切换 /
 *            DIV_CORE / DIV_APB / FLS 分频 / Flash 等待周期
 *
 *          hal_clock —— 外设时钟独占：
 *            1. SCG 分频器门控（SOSC/FIRC/SIRC/PLL 的 DIV1/DIV2，外设时钟源）
 *            2. PCC/APC 外设时钟门控 + 源选择 + 分频
 *            3. 频率查询（含系统时钟树，只读）
 *            4. 启动自检 + 错误记录（量产诊断）
 *
 *          禁止：本模块不提供修改系统时钟树的 API（set_sys_source 等已删除）。
 *          换 MCU 只改 hal_clock_<mcu>.c，接口不变。
 *
 *          时钟树（CVM014x, 16M 晶振）：
 *            SOSC(16M) ─→ PLL(120M) ─→ clk_sys(120M) ─→ clk_core(120M)
 *                                └→ clk_apb(60M) ─→ clk_fls(8M)
 *            PLL_DIV1/2、SOSC/FIRC/SIRC_DIV1/2 ─→ 外设时钟源（PCC 再选择/分频）
 *
 *          状态码遵循 hal_comm 规范：可失败接口统一返回 @ref hal_status_t；
 *          失败详情（阶段/时钟/配置表下标）经 hal_clock_get_last_error() 获取。
 *
 * 用法示例：
 * @code
 *   hal_clock_init();                       // 建句柄 + 启动树自检
 *   hal_clock_cfg_apply();                  // 批量应用 cfg_clock.c 配置表
 *   hal_clock_enable(HAL_CLOCK_UART2, &f);  // 外设驱动取时钟频率
 * @endcode
 *
 * @note    遵守 MISRA C:2012 Required 规则。
 */

#ifndef HAL_CLOCK_H
#define HAL_CLOCK_H

#include "hal_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================
 * 时钟源（平台无关）
 * ================================================================ */
typedef enum {
    HAL_CLOCK_SRC_NONE    = 0,  /**< 无源选择（仅门控类外设时钟用） */
    HAL_CLOCK_SRC_SOSC    = 1,  /**< 外部晶振 */
    HAL_CLOCK_SRC_FIRC    = 2,  /**< 内部快速 RC（48M） */
    HAL_CLOCK_SRC_SIRC    = 3,  /**< 内部慢速 RC（8M） */
    HAL_CLOCK_SRC_PLL     = 4,  /**< 锁相环输出 */

    /* DIV2 族：通信外设（UART/SPI/I2C）的可选源 */
    HAL_CLOCK_SRC_SOSC_DIV2 = 5,  /**< SOSC/2 */
    HAL_CLOCK_SRC_PLL_DIV2  = 6,  /**< PLL/2 */
    HAL_CLOCK_SRC_FIRC_DIV2 = 7,  /**< FIRC/2 */
    HAL_CLOCK_SRC_SIRC_DIV2 = 8   /**< SIRC/2 */
} hal_clock_source_t;

/* ================================================================
 * 时钟名（平台无关抽象，按能力分类）
 *
 * 分类对应底层寄存器能力，hal_clock 据此做参数前置校验：
 *   - 只读类：SystemInit 所有，仅 get_freq
 *   - SCG 分频器类：源固定为对应原始源，div ∈ {1,2,4,8,16,32,64}
 *   - 源选择类（UART/SPI/I2C）：源只能选 *_DIV2 族，无分频
 *   - 源+分频类（ADC）：源选原始源，div = 1 或偶数 2~16
 *   - 仅门控类（PORT/PDB/PWM/DMA）：源填 NONE，无分频
 * ================================================================ */
typedef enum {
    /* —— 只读：系统时钟树（SystemInit 所有）—— */
    HAL_CLOCK_SYS  = 0,   /**< 系统时钟 clk_sys */
    HAL_CLOCK_CORE = 1,   /**< 内核时钟 clk_core */
    HAL_CLOCK_APB  = 2,   /**< 总线时钟 clk_apb（FlexCAN 工作时钟，无独立枚举） */
    HAL_CLOCK_FLS  = 3,   /**< Flash 时钟 clk_fls */
    HAL_CLOCK_SOSC = 4,   /**< 外部晶振 */
    HAL_CLOCK_FIRC = 5,   /**< 内部快速 RC */
    HAL_CLOCK_SIRC = 6,   /**< 内部慢速 RC */
    HAL_CLOCK_PLL  = 7,   /**< 锁相环输出 */

    /* —— SCG 分频器时钟（hal_clock 按需门控）—— */
    HAL_CLOCK_SOSC_DIV1 = 8,  /**< SOSC_DIV1 */
    HAL_CLOCK_SOSC_DIV2 = 9,  /**< SOSC_DIV2 */
    HAL_CLOCK_FIRC_DIV1 = 10, /**< FIRC_DIV1 */
    HAL_CLOCK_FIRC_DIV2 = 11, /**< FIRC_DIV2 */
    HAL_CLOCK_SIRC_DIV1 = 12, /**< SIRC_DIV1 */
    HAL_CLOCK_SIRC_DIV2 = 13, /**< SIRC_DIV2 */
    HAL_CLOCK_PLL_DIV1  = 14, /**< PLL_DIV1 */
    HAL_CLOCK_PLL_DIV2  = 15, /**< PLL_DIV2（节点名，实际分频由 cfg 表 div 决定） */

    /* —— 源选择类（UART/SPI/I2C）：源 = *_DIV2 族，无分频 —— */
    HAL_CLOCK_UART0 = 16, /**< UART0 */
    HAL_CLOCK_UART1 = 17, /**< UART1 */
    HAL_CLOCK_UART2 = 18, /**< UART2 */
    HAL_CLOCK_UART3 = 19, /**< UART3 */
    HAL_CLOCK_SPI0  = 20, /**< SPI0 */
    HAL_CLOCK_SPI1  = 21, /**< SPI1 */
    HAL_CLOCK_SPI2  = 22, /**< SPI2 */
    HAL_CLOCK_I2C   = 23, /**< I2C */

    /* —— 源 + 分频类（ADC）—— */
    HAL_CLOCK_ADC0  = 24, /**< ADC0 */
    HAL_CLOCK_ADC1  = 25, /**< ADC1 */

    /* —— 仅门控类（APB/CORE 时钟域外设）—— */
    HAL_CLOCK_PORTA    = 26,   /**< GPIO 端口 A 时钟 */
    HAL_CLOCK_PORTB    = 27,   /**< GPIO 端口 B 时钟 */
    HAL_CLOCK_PORTC    = 28,   /**< GPIO 端口 C 时钟 */
    HAL_CLOCK_PORTD    = 29,   /**< GPIO 端口 D 时钟 */
    HAL_CLOCK_PORTE    = 30,   /**< GPIO 端口 E 时钟 */
    HAL_CLOCK_PDB0     = 31,   /**< ADC 触发器 0 */
    HAL_CLOCK_PDB1     = 32,   /**< ADC 触发器 1 */
    HAL_CLOCK_PWMLITE0 = 33,   /**< PWM Lite 输出 0 */
    HAL_CLOCK_PWMLITE1 = 34,   /**< PWM Lite 输出 1 */
    HAL_CLOCK_PWMLITE2 = 35,   /**< PWM Lite 输出 2 */
    HAL_CLOCK_PWMLITE3 = 36,   /**< PWM Lite 输出 3 */
    HAL_CLOCK_PWMLITE4 = 37,   /**< PWM Lite 输出 4 */
    HAL_CLOCK_DMA      = 38,   /**< eDMA */
    HAL_CLOCK_DMAMUX   = 39,   /**< DMAMUX */
    HAL_CLOCK_CMU_PLL  = 40,   /**< CMU 监测 PLL（hal_cmu 用） */
    HAL_CLOCK_CMU_FIRC = 41,   /**< CMU 监测 FIRC（hal_cmu 用） */
    HAL_CLOCK_CMU_SOSC = 42,   /**< CMU 监测 SOSC（hal_cmu 用） */

    HAL_CLOCK_NUM      /**< 时钟名个数 */
} hal_clock_name_t;

/* ================================================================
 * 配置表项（cfg_clock.c 中定义，纯数据）
 * 分频/源的合法值按上方分类规则填写，非法值在 apply 时被拒绝
 * ================================================================ */
typedef struct {
    hal_clock_name_t   name;   /**< 目标时钟名 */
    hal_clock_source_t source; /**< 时钟源（仅门控类填 HAL_CLOCK_SRC_NONE） */
    uint32_t           div;    /**< 分频（无分频能力的外设填 1） */
    bool               enable; /**< 是否使能 */
} hal_clock_cfg_item_t;

/* ================================================================
 * 诊断：最近一次失败的阶段与时钟
 * @note  公共 API 返回 hal_status_t 概括成功/失败类别，
 *        本结构提供细粒度定位（阶段/时钟/配置表下标）。
 * ================================================================ */
typedef enum {
    HAL_CLOCK_ERR_NONE     = 0,  /**< 无错误 */
    HAL_CLOCK_ERR_NOT_INIT = 1,  /**< 模块未初始化 */
    HAL_CLOCK_ERR_PARAM    = 2,  /**< 参数/能力校验失败（源或分频非法） */
    HAL_CLOCK_ERR_STARTUP  = 3,  /**< 启动时钟树自检失败（SystemInit 结果异常） */
    HAL_CLOCK_ERR_DIVIDER  = 4,  /**< SCG 分频器配置/自动使能失败 */
    HAL_CLOCK_ERR_CONFIG   = 5,  /**< 底层 ConfigureClock 返回失败 */
    HAL_CLOCK_ERR_READBACK = 6   /**< 配置后回读频率失败 */
} hal_clock_err_stage_t;

typedef struct {
    hal_clock_err_stage_t stage; /**< 失败阶段 */
    hal_clock_name_t      name;  /**< 涉及时钟（参数错误时为非法入参本身） */
    uint16_t              item;  /**< 配置表下标（非表驱动调用时为 0） */
} hal_clock_err_t;

/* ================================================================
 * API（由 hal_clock_<mcu>.c 实现）
 * ================================================================ */

/**
 * @brief  初始化时钟模块
 * @return @ref hal_status_t
 * @retval HAL_OK           成功（含重复调用的幂等返回）
 * @retval HAL_ERR_HARDWARE 启动时钟树自检失败（查 hal_clock_get_last_error）
 * @note   建 ClockDrv 底层句柄 + 只读自检启动时钟树
 *         （SOSC/PLL/SYS/CORE/APB 频率与期望值比对，任一不符记录
 *         HAL_CLOCK_ERR_STARTUP 并返回失败）。
 */
hal_status_t hal_clock_init(void);

/**
 * @brief  批量应用配置表（cfg_clock.c）
 * @return @ref hal_status_t
 * @retval HAL_OK           全部配置成功
 * @retval HAL_ERR_NOT_INIT 尚未初始化
 * @retval HAL_ERR_PARAM    条目参数/能力校验失败
 * @retval HAL_ERR_HARDWARE 底层配置或回读失败
 * @note   两遍扫描：先应用 SCG 分频器条目（先建源），再应用外设条目，
 *         因此表中条目顺序无关。任一条目失败即返回并记录表下标
 *         （hal_clock_get_last_error 的 item 字段）。
 *         在 hal_clock_init() 之后调用。
 */
hal_status_t hal_clock_cfg_apply(void);

/**
 * @brief  按配置表登记项使能外设时钟并返回其频率（外设驱动统一入口）
 * @param[in]  name 外设时钟名（如 HAL_CLOCK_UART2）
 * @param[out] freq 输出频率（Hz），可为 NULL（不关心频率时）
 * @return @ref hal_status_t
 * @retval HAL_OK           成功
 * @retval HAL_ERR_NOT_INIT 尚未初始化
 * @retval HAL_ERR_PARAM    未登记 / 登记为 enable=false / 参数非法
 * @retval HAL_ERR_HARDWARE 底层配置或回读失败
 * @note   在 cfg_clock.c 中查到该时钟的登记项后按其源/分频真实使能，并回读校验。
 *         未登记或登记为 enable=false 的时钟直接拒绝——配置表是唯一真源。
 *         外设（uart/spi/i2c/adc...）初始化时调用本函数获取时钟频率，
 *         禁止自行调用底层 SDK 时钟接口。失败时 *freq 置 0。
 */
hal_status_t hal_clock_enable(hal_clock_name_t name, uint32_t *freq);

/**
 * @brief  关闭外设时钟（低功耗/故障恢复用）
 * @param[in] name 外设时钟名
 * @return @ref hal_status_t
 * @retval HAL_OK           成功
 * @retval HAL_ERR_PARAM    未登记 / 参数非法
 * @retval HAL_ERR_HARDWARE 底层配置失败
 * @note   按配置表登记项的源/分频保持不变，仅关闭门控。
 */
hal_status_t hal_clock_disable(hal_clock_name_t name);

/**
 * @brief  运行时重配某个外设/SCG 分频器时钟（shell 调试用）
 * @param[in] name   时钟名（外设或 SCG 分频器）
 * @param[in] src    时钟源（按分类规则）
 * @param[in] div    分频（按分类规则，无分频能力填 1）
 * @param[in] enable 是否使能
 * @return @ref hal_status_t
 * @retval HAL_OK           成功
 * @retval HAL_ERR_NOT_INIT 尚未初始化
 * @retval HAL_ERR_PARAM    时钟名/源/分频不符合能力分类规则
 * @retval HAL_ERR_HARDWARE 底层配置或回读失败
 * @note   按能力分类做源/分频前置校验（SDK 对非法 div 有静默缺陷，见方案文档 §6）。
 *         系统时钟树时钟名（SYS/CORE/APB/FLS/SOSC/...）直接拒绝。
 *         通信外设若依赖的 SCG 分频器未使能，返回错误，由板级配置指定共享分频。
 */
hal_status_t hal_clock_configure(hal_clock_name_t name, hal_clock_source_t src,
                                 uint32_t div, bool enable);

/**
 * @brief  查询某个时钟当前频率（任意时钟名，含系统时钟树，只读）
 * @param[in]  name 时钟名
 * @param[out] freq 输出频率（Hz）
 * @return @ref hal_status_t
 * @retval HAL_OK            成功（freq 有效）
 * @retval HAL_ERR_PARAM     freq 空指针 / 时钟名非法
 * @retval HAL_ERR_NOT_INIT  尚未初始化
 * @retval HAL_ERR_NOT_READY 时钟未使能（正常查询结果，如未启动的外设）
 * @note    只读查询失败不记入 last_error（错误记录只反映配置类失败）。
 */
hal_status_t hal_clock_get_freq(hal_clock_name_t name, uint32_t *freq);

/**
 * @brief  取最近一次错误记录（量产诊断，shell 打印用）
 * @return 错误记录指针（恒非 NULL，stage=NONE 表示无错误）
 */
const hal_clock_err_t *hal_clock_get_last_error(void);

/* ── 低功耗用系统时钟切换 ──────────────────────────────────────
 * 系统时钟树归 SystemInit，常规配置路径（cfg_clock 表）把 SYS 当只读。
 * 下面两个接口是**唯一**允许改 SYS 源的入口，专供进入 STOP 前后使用：
 * 切到 FIRC(48 MHz) 才能关掉 PLL，否则功耗降不下来。
 *
 * 风险提示：切换瞬间 APB 频率随之改变，串口等依赖 APB 的外设会短暂失步；
 * 必须成对调用，且恢复后调用方需重建 SysTick 的 1 ms 重载值。 */

/** @brief 把系统时钟切到 FIRC(48 MHz)
 *  @retval HAL_OK 已切换
 *  @retval HAL_ERR_HARDWARE SDK 拒绝该配置
 *  @retval HAL_ERR_NOT_INIT 未初始化 */
hal_status_t hal_clock_sys_to_firc(void);

/** @brief 把系统时钟切回 PLL(120 MHz)
 *  @retval HAL_OK 已恢复
 *  @retval HAL_ERR_HARDWARE SDK 拒绝该配置 */
hal_status_t hal_clock_sys_restore(void);

/** @brief 以 LPO 128 kHz 为 LPIT 唤醒计时器供时钟。 */
hal_status_t hal_clock_lpit_wake_set(bool enable);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CLOCK_H */
