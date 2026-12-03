/**
 * @file    hal_clock_cvm014x.c
 * @brief   CVM014x 外设时钟管理平台实现
 *
 * 职责边界（量产约定，详见 doc/CVM014x_时钟HAL_量产方案.md）：
 *   - 本文件是全工程唯一 include SDK clock_drv.h 的地方；
 *   - 系统时钟树（SOSC/PLL/clk_sys/clk_core/clk_apb/clk_fls）归
 *     SystemInit()（startup，_USE_EXT_OSC_）所有，本层只读自检，不写；
 *   - 本层独占外设时钟：SCG 分频器门控 + PCC/APC 门控/源选择/分频；
 *   - 每类时钟的合法源/分频在进 SDK 前前置校验（SDK 对非法 div 有
 *     静默缺陷：ADC 奇数/超范围分频不报错、SCG 分频器非法 div 关 gate）。
 */

#include "hal_clock.h"
#include <stddef.h>
#include <string.h>
#include "drivers/clock/clock_drv.h"
#include "acg_reg.h"
#include "drivers/cpu/cva/CVM014x.h"
#include "drivers/cpu/startup/system_M014x.h"

/* 外部配置文件：外设时钟配置表（纯数据，唯一真源） */
#include "cfg_clock.h"

/* ================================================================
 * 启动时钟树期望值（只读自检用）
 * 注意：改晶振/PLL 频率需同步修改 system_M014x.c 的 SystemInit()！
 * ================================================================ */
#define HAL_CLOCK_XTAL_HZ  ( 16000000UL)   /* 外部晶振 16M */
#define HAL_CLOCK_PLL_HZ   (120000000UL)   /* PLL 输出 120M */
#define HAL_CLOCK_APB_HZ   ( 60000000UL)   /* clk_apb = PLL/2 */

/* ================================================================
 * 底层句柄与错误记录
 * ================================================================ */
static ClockDrvType s_clock;
static bool         s_inited = false;
static hal_clock_err_t s_err = { HAL_CLOCK_ERR_NONE, HAL_CLOCK_SYS, 0U };

/** @brief 记录错误（name/item 为本次调用上下文） */
static void err_record(hal_clock_err_stage_t stage, hal_clock_name_t name, uint16_t item)
{
    s_err.stage = stage;
    s_err.name  = name;
    s_err.item  = item;
}

/** @brief 内部失败阶段 → 统一状态码（读最近一次 s_err.stage）
 *  @details NOT_INIT/PARAM 映射为对应通用错误码;
 *           STARTUP/DIVIDER/CONFIG/READBACK 均属底层硬件/配置失败,
 *           统一映射 HAL_ERR_HARDWARE, 细粒度定位看 s_err.stage。 */
static hal_status_t stage_to_status(void)
{
    switch (s_err.stage) {
    case HAL_CLOCK_ERR_NOT_INIT:
        return HAL_ERR_NOT_INIT;
    case HAL_CLOCK_ERR_PARAM:
        return HAL_ERR_PARAM;
    default:
        return HAL_ERR_HARDWARE;
    }
}

/* ================================================================
 * 时钟能力分类
 *   与 SDK clock_drv.c 各 Set*Clock 函数的实际能力一一对应
 * ================================================================ */
typedef enum {
    CAP_RO = 0,    /* 只读：系统时钟树（SystemInit 所有） */
    CAP_SCG_DIV,   /* SCG 分频器：源固定为对应原始源，div ∈ 2^n */
    CAP_SRC,       /* PCC 源选择（UART/SPI/I2C）：源 = *_DIV2 族，无分频 */
    CAP_SRC_DIV,   /* PCC 源+分频（ADC）：源 = 原始源，div = 1 或偶数 2~16 */
    CAP_GATE,      /* 仅门控（PORT/PDB/PWM/DMA...）：无源无分频 */
    CAP_BAD        /* 未映射（非法枚举） */
} clock_cap_t;

/* 时钟名 → SDK 时钟名 + 能力类别（编译期静态映射表） */
typedef struct {
    ClockDrv_NamesType drv;   /* SDK 时钟名 */
    clock_cap_t        cap;   /* 能力类别 */
} clock_map_t;

static const clock_map_t s_map[HAL_CLOCK_NUM] =
{
    /* 只读：系统时钟树 */
    [HAL_CLOCK_SYS]       = { CLOCKDRV_SYS,       CAP_RO },
    [HAL_CLOCK_CORE]      = { CLOCKDRV_CORE,      CAP_RO },
    [HAL_CLOCK_APB]       = { CLOCKDRV_APB,       CAP_RO },
    [HAL_CLOCK_FLS]       = { CLOCKDRV_FLS,       CAP_RO },
    [HAL_CLOCK_SOSC]      = { CLOCKDRV_SOSC,      CAP_RO },
    [HAL_CLOCK_FIRC]      = { CLOCKDRV_FIRC,      CAP_RO },
    [HAL_CLOCK_SIRC]      = { CLOCKDRV_SIRC,      CAP_RO },
    [HAL_CLOCK_PLL]       = { CLOCKDRV_PLL,       CAP_RO },
    /* SCG 分频器 */
    [HAL_CLOCK_SOSC_DIV1] = { CLOCKDRV_SOSC_DIV1, CAP_SCG_DIV },
    [HAL_CLOCK_SOSC_DIV2] = { CLOCKDRV_SOSC_DIV2, CAP_SCG_DIV },
    [HAL_CLOCK_FIRC_DIV1] = { CLOCKDRV_FIRC_DIV1, CAP_SCG_DIV },
    [HAL_CLOCK_FIRC_DIV2] = { CLOCKDRV_FIRC_DIV2, CAP_SCG_DIV },
    [HAL_CLOCK_SIRC_DIV1] = { CLOCKDRV_SIRC_DIV1, CAP_SCG_DIV },
    [HAL_CLOCK_SIRC_DIV2] = { CLOCKDRV_SIRC_DIV2, CAP_SCG_DIV },
    [HAL_CLOCK_PLL_DIV1]  = { CLOCKDRV_PLL_DIV1,  CAP_SCG_DIV },
    [HAL_CLOCK_PLL_DIV2]  = { CLOCKDRV_PLL_DIV2,  CAP_SCG_DIV },
    /* 源选择类（UART/SPI/I2C） */
    [HAL_CLOCK_UART0]     = { CLOCKDRV_UART0,     CAP_SRC },
    [HAL_CLOCK_UART1]     = { CLOCKDRV_UART1,     CAP_SRC },
    [HAL_CLOCK_UART2]     = { CLOCKDRV_UART2,     CAP_SRC },
    [HAL_CLOCK_UART3]     = { CLOCKDRV_UART3,     CAP_SRC },
    [HAL_CLOCK_SPI0]      = { CLOCKDRV_SPI0,      CAP_SRC },
    [HAL_CLOCK_SPI1]      = { CLOCKDRV_SPI1,      CAP_SRC },
    [HAL_CLOCK_SPI2]      = { CLOCKDRV_SPI2,      CAP_SRC },
    [HAL_CLOCK_I2C]       = { CLOCKDRV_I2C,       CAP_SRC },
    /* 源+分频类（ADC） */
    [HAL_CLOCK_ADC0]      = { CLOCKDRV_ADC0,      CAP_SRC_DIV },
    [HAL_CLOCK_ADC1]      = { CLOCKDRV_ADC1,      CAP_SRC_DIV },
    /* 仅门控类 */
    [HAL_CLOCK_PORTA]     = { CLOCKDRV_PORTA,     CAP_GATE },
    [HAL_CLOCK_PORTB]     = { CLOCKDRV_PORTB,     CAP_GATE },
    [HAL_CLOCK_PORTC]     = { CLOCKDRV_PORTC,     CAP_GATE },
    [HAL_CLOCK_PORTD]     = { CLOCKDRV_PORTD,     CAP_GATE },
    [HAL_CLOCK_PORTE]     = { CLOCKDRV_PORTE,     CAP_GATE },
    [HAL_CLOCK_PDB0]      = { CLOCKDRV_PDB0,      CAP_GATE },
    [HAL_CLOCK_PDB1]      = { CLOCKDRV_PDB1,      CAP_GATE },
    [HAL_CLOCK_PWMLITE0]  = { CLOCKDRV_PWMLITE0,  CAP_GATE },
    [HAL_CLOCK_PWMLITE1]  = { CLOCKDRV_PWMLITE1,  CAP_GATE },
    [HAL_CLOCK_PWMLITE2]  = { CLOCKDRV_PWMLITE2,  CAP_GATE },
    [HAL_CLOCK_PWMLITE3]  = { CLOCKDRV_PWMLITE3,  CAP_GATE },
    [HAL_CLOCK_PWMLITE4]  = { CLOCKDRV_PWMLITE4,  CAP_GATE },
    [HAL_CLOCK_DMA]       = { CLOCKDRV_DMA,       CAP_GATE },
    [HAL_CLOCK_DMAMUX]    = { CLOCKDRV_DMA_MUX,   CAP_GATE },
    [HAL_CLOCK_CMU_PLL]   = { CLOCKDRV_CMUP,      CAP_GATE },
    [HAL_CLOCK_CMU_FIRC]  = { CLOCKDRV_CMUF,      CAP_GATE },
    [HAL_CLOCK_CMU_SOSC]  = { CLOCKDRV_CMUS,      CAP_GATE },
    /* 注：FlexCAN 无独立外设时钟，工作时钟 = APB（HAL_CLOCK_APB） */
};

/* 取映射（枚举先转无符号再比范围，避免有符号比较告警） */
static const clock_map_t *get_map(hal_clock_name_t name)
{
    if ((uint32_t)name >= (uint32_t)HAL_CLOCK_NUM) {
        return NULL;
    }
    return &s_map[name];
}

/* ================================================================
 * 时钟源映射：hal_clock_source_t → SDK 时钟源名
 * （SDK 枚举顺序为 SOSC/SIRC/FIRC/PLL，与本抽象不同，须单独映射）
 * ================================================================ */
static ClockDrv_NamesType map_source(hal_clock_source_t src)
{
    switch (src) {
    case HAL_CLOCK_SRC_NONE:     return CLOCKDRV_SOSC;  /* 占位，仅门控类不读源 */
    case HAL_CLOCK_SRC_SOSC:     return CLOCKDRV_SOSC;
    case HAL_CLOCK_SRC_FIRC:     return CLOCKDRV_FIRC;
    case HAL_CLOCK_SRC_SIRC:     return CLOCKDRV_SIRC;
    case HAL_CLOCK_SRC_PLL:      return CLOCKDRV_PLL;
    case HAL_CLOCK_SRC_SOSC_DIV2: return CLOCKDRV_SOSC_DIV2;
    case HAL_CLOCK_SRC_PLL_DIV2:  return CLOCKDRV_PLL_DIV2;
    case HAL_CLOCK_SRC_FIRC_DIV2: return CLOCKDRV_FIRC_DIV2;
    case HAL_CLOCK_SRC_SIRC_DIV2: return CLOCKDRV_SIRC_DIV2;
    default:                     return CLOCKDRV_CLOCK_NUM;
    }
}

/* DIV2 族源 → 对应的 SCG 分频器时钟名（依赖兜底用） */
static hal_clock_name_t div_name_of_source(hal_clock_source_t src)
{
    switch (src) {
    case HAL_CLOCK_SRC_SOSC_DIV2: return HAL_CLOCK_SOSC_DIV2;
    case HAL_CLOCK_SRC_PLL_DIV2:  return HAL_CLOCK_PLL_DIV2;
    case HAL_CLOCK_SRC_FIRC_DIV2: return HAL_CLOCK_FIRC_DIV2;
    case HAL_CLOCK_SRC_SIRC_DIV2: return HAL_CLOCK_SIRC_DIV2;
    default:                      return HAL_CLOCK_NUM;
    }
}

/* SCG 分频器时钟名 → 其固定原始源（参数校验用） */
static hal_clock_source_t raw_source_of_div(hal_clock_name_t name)
{
    switch (name) {
    case HAL_CLOCK_SOSC_DIV1:
    case HAL_CLOCK_SOSC_DIV2: return HAL_CLOCK_SRC_SOSC;
    case HAL_CLOCK_FIRC_DIV1:
    case HAL_CLOCK_FIRC_DIV2: return HAL_CLOCK_SRC_FIRC;
    case HAL_CLOCK_SIRC_DIV1:
    case HAL_CLOCK_SIRC_DIV2: return HAL_CLOCK_SRC_SIRC;
    case HAL_CLOCK_PLL_DIV1:
    case HAL_CLOCK_PLL_DIV2:  return HAL_CLOCK_SRC_PLL;
    default:                  return HAL_CLOCK_SRC_NONE;
    }
}

/* ================================================================
 * 参数校验（SDK 静默缺陷兜底，规则见方案文档 §6）
 * ================================================================ */

/* 分频 ∈ {1,2,4,8,16,32,64}（SCG 分频器硬件为 2^n） */
static bool div_is_pow2(uint32_t div)
{
    return ((div != 0U) && (div <= 64U) && ((div & (div - 1U)) == 0U));
}

/* ADC 分频 = 1 或偶数 2~16（SDK 寄存器语义: reg=div/2, 奇数会静默错频） */
static bool div_is_adc_ok(uint32_t div)
{
    return ((div == 1U) ||
            ((div >= 2U) && (div <= 16U) && ((div % 2U) == 0U)));
}

/* 源是否属于 DIV2 族 */
static bool src_is_div2_family(hal_clock_source_t src)
{
    return ((src == HAL_CLOCK_SRC_SOSC_DIV2) || (src == HAL_CLOCK_SRC_PLL_DIV2) ||
            (src == HAL_CLOCK_SRC_FIRC_DIV2) || (src == HAL_CLOCK_SRC_SIRC_DIV2));
}

/* 源是否属于原始源族（SOSC/FIRC/SIRC/PLL） */
static bool src_is_raw_family(hal_clock_source_t src)
{
    return ((src == HAL_CLOCK_SRC_SOSC) || (src == HAL_CLOCK_SRC_FIRC) ||
            (src == HAL_CLOCK_SRC_SIRC) || (src == HAL_CLOCK_SRC_PLL));
}

/**
 * @brief 按能力分类校验 name/src/div 组合
 * @return true=合法
 */
static bool valid_params(const clock_map_t *m, hal_clock_name_t name,
                         hal_clock_source_t src, uint32_t div)
{
    switch (m->cap) {
    case CAP_RO:
        /* 系统时钟树归 SystemInit，禁止经本层配置 */
        (void)name; (void)src; (void)div;
        return false;
    case CAP_SCG_DIV:
        /* 源必须是对应原始源，分频必须 2^n */
        return ((src == raw_source_of_div(name)) && div_is_pow2(div));
    case CAP_SRC:
        /* 源只能 DIV2 族，无分频（必须填 1） */
        return (src_is_div2_family(src) && (div == 1U));
    case CAP_SRC_DIV:
        /* 源只能原始源族，分频 1 或偶数 2~16 */
        return (src_is_raw_family(src) && div_is_adc_ok(div));
    case CAP_GATE:
        /* 无源无分频 */
        return ((src == HAL_CLOCK_SRC_NONE) && (div == 1U));
    default:
        return false;
    }
}

/* ================================================================
 * 启动时钟树自检（只读）
 * ================================================================ */
static const struct {
    hal_clock_name_t name;   /* 时钟名 */
    uint32_t         hz;     /* 期望频率 */
} s_expect[] = {
    { HAL_CLOCK_SOSC, HAL_CLOCK_XTAL_HZ },
    { HAL_CLOCK_PLL,  HAL_CLOCK_PLL_HZ  },
    { HAL_CLOCK_SYS,  HAL_CLOCK_PLL_HZ  },
    { HAL_CLOCK_CORE, HAL_CLOCK_PLL_HZ  },
    { HAL_CLOCK_APB,  HAL_CLOCK_APB_HZ  },
    /* 注：不查 FLS——SDK 的 GetFlsFreq 依赖 FLS 的 PCC 门控位，
     * 该位复位默认值未经确认，查询失败会误伤自检 */
};

static bool check_startup_tree(void)
{
    uint32_t i;
    uint32_t freq = 0U;

    for (i = 0U; i < (uint32_t)(sizeof(s_expect) / sizeof(s_expect[0])); i++) {
        const clock_map_t *m = get_map(s_expect[i].name);
        if ((m == NULL) ||
            !ClockDrv_GetFreq(&s_clock, m->drv, &freq) ||
            (freq != s_expect[i].hz)) {
            err_record(HAL_CLOCK_ERR_STARTUP, s_expect[i].name, 0U);
            return false;
        }
    }
    return true;
}

/* ================================================================
 * 底层配置封装（写寄存器 + 回读校验）
 * ================================================================ */
static bool sdk_configure(hal_clock_name_t name, hal_clock_source_t src,
                          uint32_t div, bool enable)
{
    const clock_map_t *m = get_map(name);
    ClockDrv_ModuleClkConfigType mcfg = {0};   /* 清零，防未初始化字段 */
    uint32_t freq = 0U;

    if (m == NULL) {
        err_record(HAL_CLOCK_ERR_PARAM, name, 0U);
        return false;
    }

    mcfg.gating = enable;
    mcfg.source = map_source(src);
    mcfg.mult   = 0U;
    mcfg.div    = (uint16_t)div;

    if (!ClockDrv_ConfigureClock(&s_clock, m->drv, &mcfg)) {
        err_record(HAL_CLOCK_ERR_CONFIG, name, 0U);
        return false;
    }

    /* 使能后回读校验：gate 未生效/源未锁定等在此暴露 */
    if (enable) {
        if (!ClockDrv_GetFreq(&s_clock, m->drv, &freq) || (freq == 0U)) {
            err_record(HAL_CLOCK_ERR_READBACK, name, 0U);
            return false;
        }
    }
    return true;
}

/* ================================================================
 * 分频器由板级表配置。依赖方读取频率，避免意外改变共享分频。
 * ================================================================ */
static bool ensure_div_source(hal_clock_source_t src)
{
    hal_clock_name_t div_name = div_name_of_source(src);
    uint32_t freq = 0U;

    if (div_name == HAL_CLOCK_NUM) {
        return true;   /* 非 DIV2 族源，无需兜底 */
    }

    if (ClockDrv_GetFreq(&s_clock, get_map(div_name)->drv, &freq) && freq != 0U) {
        return true;   /* 已使能 */
    }

    err_record(HAL_CLOCK_ERR_DIVIDER, div_name, 0U);
    return false;
}

/* ================================================================
 * 初始化
 * ================================================================ */

/**
 * @brief  初始化时钟模块（建句柄 + 只读自检启动时钟树）
 * @return @ref hal_status_t
 * @retval HAL_OK           成功（含重复调用的幂等返回）
 * @retval HAL_ERR_HARDWARE 启动自检失败（详见 hal_clock_get_last_error）
 */
hal_status_t hal_clock_init(void)
{
    ClockDrv_InitParamsType params;

    if (s_inited) {
        return HAL_OK;   /* 幂等 */
    }

    params.fircFreq     = CPU_INT_FAST_CLK_HZ;
    params.sircFreq     = CPU_INT_SLOW_CLK_HZ;
    params.xtalClkFreq  = HAL_CLOCK_XTAL_HZ;
    params.rtcClkInFreq = 0U;
    params.tclkFreq[0]  = 0U;
    params.tclkFreq[1]  = 0U;
    params.tclkFreq[2]  = 0U;

    ClockDrv_Init(&s_clock, ACG, APC, SCG, PCC, &params);

    /* 只读自检 SystemInit 的结果（本层不再写系统时钟树） */
    if (!check_startup_tree()) {
        return HAL_ERR_HARDWARE;
    }

    /* SCG 分频器门控与外设时钟统一由 cfg_clock.c 配置表驱动
     * （hal_clock_cfg_apply 或各外设驱动的 hal_clock_enable） */

    s_inited = true;
    return HAL_OK;
}

/* ================================================================
 * 运行时配置（外设 / SCG 分频器）
 * ================================================================ */

/**
 * @brief  运行时重配某个外设/SCG 分频器时钟
 * @param[in] name   时钟名
 * @param[in] src    时钟源（按能力分类规则）
 * @param[in] div    分频（按能力分类规则）
 * @param[in] enable 是否使能
 * @return @ref hal_status_t（细粒度失败阶段见 hal_clock_get_last_error）
 */
hal_status_t hal_clock_configure(hal_clock_name_t name, hal_clock_source_t src,
                                 uint32_t div, bool enable)
{
    const clock_map_t *m = get_map(name);

    if (!s_inited) {
        err_record(HAL_CLOCK_ERR_NOT_INIT, name, 0U);
        return HAL_ERR_NOT_INIT;
    }
    if (m == NULL) {
        err_record(HAL_CLOCK_ERR_PARAM, name, 0U);
        return HAL_ERR_PARAM;
    }
    if (!valid_params(m, name, src, div)) {
        err_record(HAL_CLOCK_ERR_PARAM, name, 0U);
        return HAL_ERR_PARAM;
    }

    /* 通信外设（源选择类）：确保依赖的 SCG 分频器已使能 */
    if ((m->cap == CAP_SRC) && enable && src_is_div2_family(src)) {
        if (!ensure_div_source(src)) {
            return stage_to_status();
        }
    }

    if (!sdk_configure(name, src, div, enable)) {
        return stage_to_status();
    }
    return HAL_OK;
}

/* ================================================================
 * 配置表查询（enable/disable 的真源）
 * ================================================================ */
static const hal_clock_cfg_item_t *find_cfg_item(hal_clock_name_t name)
{
    uint16_t i;

    for (i = 0U; i < hal_clock_cfg_num; i++) {
        if (hal_clock_cfg[i].name == name) {
            return &hal_clock_cfg[i];
        }
    }
    return NULL;
}

/* ================================================================
 * 批量应用配置表：两遍扫描（先 SCG 分频器建源，后外设），条目顺序无关
 * ================================================================ */
static bool apply_item(uint16_t idx)
{
    const hal_clock_cfg_item_t *it = &hal_clock_cfg[idx];

    if (hal_clock_configure(it->name, it->source, it->div, it->enable) != HAL_OK) {
        s_err.item = idx;   /* 记录失败条目下标，产线定位用 */
        return false;
    }
    return true;
}

/**
 * @brief  批量应用配置表（cfg_clock.c）
 * @return @ref hal_status_t（细粒度失败阶段与表下标见 hal_clock_get_last_error）
 */
hal_status_t hal_clock_cfg_apply(void)
{
    uint16_t i;
    const clock_map_t *m;

    if (!s_inited) {
        err_record(HAL_CLOCK_ERR_NOT_INIT, HAL_CLOCK_SYS, 0U);
        return HAL_ERR_NOT_INIT;
    }

    /* Reject malformed and duplicate entries before touching shared clocks. */
    bool seen[HAL_CLOCK_NUM] = {false};
    for (i = 0U; i < hal_clock_cfg_num; i++) {
        const hal_clock_cfg_item_t *it = &hal_clock_cfg[i];
        m = get_map(it->name);
        if (m == NULL || seen[it->name] ||
            !valid_params(m, it->name, it->source, it->div)) {
            err_record(HAL_CLOCK_ERR_PARAM, it->name, i);
            return HAL_ERR_PARAM;
        }
        seen[it->name] = true;
    }

    /* 父节点必须存在：外设挂在 DIV2 上时，那条 DIV2 条目不能缺席，
     * 否则会在写硬件阶段拿到错误的源频率。 */
    for (i = 0U; i < hal_clock_cfg_num; i++) {
        const hal_clock_cfg_item_t *it = &hal_clock_cfg[i];
        hal_clock_name_t parent;

        if (get_map(it->name)->cap != CAP_SRC) {
            continue;
        }
        parent = div_name_of_source(it->source);
        if ((parent == HAL_CLOCK_NUM) || !seen[parent]) {
            err_record(HAL_CLOCK_ERR_PARAM, it->name, i);
            return HAL_ERR_PARAM;
        }
    }

    /* 第一遍：SCG 分频器条目（外设时钟的源，必须先建） */
    for (i = 0U; i < hal_clock_cfg_num; i++) {
        m = get_map(hal_clock_cfg[i].name);
        if ((m != NULL) && (m->cap == CAP_SCG_DIV)) {
            if (!apply_item(i)) {
                return stage_to_status();
            }
        }
    }

    /* 第二遍：外设条目 */
    for (i = 0U; i < hal_clock_cfg_num; i++) {
        m = get_map(hal_clock_cfg[i].name);
        if ((m != NULL) && (m->cap != CAP_SCG_DIV)) {
            if (!apply_item(i)) {
                return stage_to_status();
            }
        }
    }
    return HAL_OK;
}

/* ================================================================
 * 使能外设时钟并返回频率（外设驱动统一入口）
 * ================================================================ */

/**
 * @brief  按配置表登记项使能外设时钟并返回其频率
 * @param[in]  name 外设时钟名
 * @param[out] freq 输出频率（Hz），可为 NULL
 * @return @ref hal_status_t（细粒度失败阶段见 hal_clock_get_last_error）
 * @note   失败时 *freq 置 0。
 */
hal_status_t hal_clock_enable(hal_clock_name_t name, uint32_t *freq)
{
    const hal_clock_cfg_item_t *it = find_cfg_item(name);

    if (!s_inited) {
        err_record(HAL_CLOCK_ERR_NOT_INIT, name, 0U);
        if (freq != NULL) { *freq = 0U; }
        return HAL_ERR_NOT_INIT;
    }

    /* 配置表是唯一真源：未登记视为配置缺失，登记 enable=false 视为板级禁用 */
    if ((it == NULL) || !it->enable) {
        err_record(HAL_CLOCK_ERR_PARAM, name, 0U);
        if (freq != NULL) { *freq = 0U; }
        return HAL_ERR_PARAM;
    }

    if (hal_clock_configure(it->name, it->source, it->div, true) != HAL_OK) {
        if (freq != NULL) { *freq = 0U; }
        return stage_to_status();
    }

    if (freq != NULL) {
        return hal_clock_get_freq(name, freq);
    }
    return HAL_OK;
}

/* ================================================================
 * 关闭外设时钟（保持登记项源/分频，仅关门控）
 * ================================================================ */

/**
 * @brief  关闭外设时钟（低功耗/故障恢复用）
 * @param[in] name 外设时钟名
 * @return @ref hal_status_t（细粒度失败阶段见 hal_clock_get_last_error）
 */
hal_status_t hal_clock_disable(hal_clock_name_t name)
{
    const hal_clock_cfg_item_t *it = find_cfg_item(name);

    if ((it == NULL) || !s_inited) {
        err_record(HAL_CLOCK_ERR_PARAM, name, 0U);
        return HAL_ERR_PARAM;
    }
    if (hal_clock_configure(it->name, it->source, it->div, false) != HAL_OK) {
        return stage_to_status();
    }
    return HAL_OK;
}

/* ================================================================
 * 查询频率（任意时钟名，只读）
 * ================================================================ */

/**
 * @brief  查询某个时钟当前频率（任意时钟名，含系统时钟树，只读）
 * @param[in]  name 时钟名
 * @param[out] freq 输出频率（Hz）
 * @return @ref hal_status_t
 * @retval HAL_OK            成功
 * @retval HAL_ERR_PARAM     freq 空指针 / 时钟名非法
 * @retval HAL_ERR_NOT_INIT  尚未初始化
 * @retval HAL_ERR_NOT_READY 时钟未使能
 * @note    只读查询失败不记入 last_error（错误记录只反映配置类失败）。
 */
hal_status_t hal_clock_get_freq(hal_clock_name_t name, uint32_t *freq)
{
    const clock_map_t *m = get_map(name);

    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }
    if ((freq == NULL) || (m == NULL)) {
        return HAL_ERR_PARAM;
    }
    if (!ClockDrv_GetFreq(&s_clock, m->drv, freq)) {
        return HAL_ERR_NOT_READY;   /* 常见于查询未使能的外设时钟 */
    }
    return HAL_OK;
}

/* ================================================================
 * 诊断
 * ================================================================ */

/**
 * @brief  取最近一次错误记录
 * @return 错误记录指针（恒非 NULL，stage=NONE 表示无错误）
 */
const hal_clock_err_t *hal_clock_get_last_error(void)
{
    return &s_err;
}

/* ================================================================
 * 低功耗用系统时钟切换
 * ================================================================ */

/* SDK ClockDrv_SetSysClock 无限等待 SYS_ST。STOP 交接期间中断已屏蔽，
 * 直接用同一组 SDK ACG 访问器，限制状态读取次数，并在所有路径重新上锁。 */
static bool sys_switch(uint32_t selector, uint32_t expect_hz_min, uint32_t expect_hz_max)
{
    uint32_t f = 0U;
    uint32_t polls = 10000U;

    AcgReg_SetLockKey(s_clock.acgReg, 0xFA8623E4U);
    AcgReg_SetSysSrcSys(s_clock.acgReg, selector);
    while ((AcgReg_GetStSysSt(s_clock.acgReg) != selector) && (polls > 0U)) {
        polls--;
    }
    AcgReg_SetLockKey(s_clock.acgReg, 0U);
    if (polls == 0U) {
        return false;
    }
    if (!ClockDrv_GetFreq(&s_clock, CLOCKDRV_SYS, &f)) {
        return false;
    }
    return (f >= expect_hz_min) && (f <= expect_hz_max);
}

hal_status_t hal_clock_sys_to_firc(void)
{
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }
    /* FIRC 标称 48 MHz，RC 有偏差，留 ±20% 容差 */
    if (!sys_switch(0U, 38000000U, 58000000U)) {
        err_record(HAL_CLOCK_ERR_READBACK, HAL_CLOCK_SYS, 0U);
        return HAL_ERR_HARDWARE;
    }
    return HAL_OK;
}

hal_status_t hal_clock_sys_restore(void)
{
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }
    /* PLL 120 MHz，同样是宽容差：只要回到 PLL 域即可，精确值由后续查询确认 */
    if (!sys_switch(2U, 100000000U, 140000000U)) {
        err_record(HAL_CLOCK_ERR_READBACK, HAL_CLOCK_SYS, 0U);
        return HAL_ERR_HARDWARE;
    }
    return HAL_OK;
}

/* LPIT 当前由 Power HAL 独占，使用与 SYS 切换无关的 LPO。 */
hal_status_t hal_clock_lpit_wake_set(bool enable)
{
    const ClockDrv_ModuleClkConfigType cfg = {
        .gating = enable,
        .source = CLOCKDRV_LPO_128K,
    };

    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }
    return ClockDrv_ConfigureClock(&s_clock, CLOCKDRV_LPIT, &cfg)
           ? HAL_OK : HAL_ERR_HARDWARE;
}
