/**
 * @file    hal_irq_cvm014x.c
 * @brief   中断管理 HAL — CVM014x 平台实现
 *
 * @details 封装 SDK irq_drv:
 *            - 优先级分组: NVIC 3 位全抢占 + 0 位子优先
 *              （本芯片 __NVIC_PRIO_BITS = 3, 优先级 0~7, 0 最高;
 *                3 位全抢占 → PRIGROUP = 4, 编号即层次, 裸机下子优先级用不到）;
 *            - SysTick 优先级单独设置: SysTick_IRQn 为负数,
 *              IrqDrv_SetPriority 的 uint16_t 参数无法传递, 走 CMSIS NVIC_SetPriority;
 *            - cfg_irq.c 表逐条应用（只配优先级, 不使能中断）;
 *            - 临界区: 嵌套计数式 PRIMASK 开关。
 *
 * @note    本文件是 Src/hal/ 目录下唯一允许 include irq_drv.h 的文件之一
 *          （uart/can 等外设 HAL 应改用 hal_irq_* 薄转发）。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 */

#include "autoconfig.h"
#include "hal_irq.h"
#include "cfg_irq.h"
#include "drivers/cpu/irq/irq_drv.h"
#include "drivers/cpu/cva/CVM014x.h"

/* ── 局部定义 ─────────────────────────────────────────────── */

/** @brief 优先级分组：3 位抢占 + 1 位子优先
 *  @details 依据用户手册 7.2.1：本芯片 NVIC 支持 16 级优先级，IPR 每个中断源
 *           占 4 位。AIRCR.PRIGROUP 表示"子优先级位数 - 1"，4 位实现下合法
 *           取值为 0~3；取 0 即 1 位子优先 + 3 位抢占（8 个抢占级），
 *           足以区分 cfg_irq 中 0~5 的 preempt。
 *           原值 4 越界，写入后硬件行为不确定。 */
#define HAL_IRQ_PRIO_GROUP   (0U)

#if defined(CONFIG_FREERTOS)
/* 内核接管 SysTick 与 PendSV，两者必须是同一最低优先级，
 * 否则调度器会被外设中断打断。取值与 FreeRTOSConfig.h 的
 * configKERNEL_INTERRUPT_PRIORITY 保持一致。 */
#define HAL_IRQ_SYSTICK_PRIO  (15U)
#else
/* 裸机协作式轮询：高于 UART(5)、低于 PDB(3)，让时基不被串口打断。 */
#define HAL_IRQ_SYSTICK_PRIO  (4U)
#endif

/* ── 局部数据 ─────────────────────────────────────────────── */

/**
 * @brief hal_irq_id_t → IRQn_Type 映射表
 * @note  下标 = hal_irq_id_t 枚举值, 严格对齐; 顺序变更须同步 hal_irq.h 枚举与 cfg_irq.c 表。
 */
static const IRQn_Type s_irq_id_map[] = {
    CAN0_ORed_0_15_MB_IRQn,  /* HAL_IRQ_CAN0_MB0_15 */
    CAN0_ORed_IRQn,          /* HAL_IRQ_CAN0_BUS */
    CAN1_ORed_0_15_MB_IRQn,  /* HAL_IRQ_CAN1_MB0_15 */
    CAN1_ORed_IRQn,          /* HAL_IRQ_CAN1_BUS */
    CAN2_ORed_0_15_MB_IRQn,  /* HAL_IRQ_CAN2_MB0_15 */
    CAN2_ORed_IRQn,          /* HAL_IRQ_CAN2_BUS */
    CAN3_ORed_0_15_MB_IRQn,  /* HAL_IRQ_CAN3_MB0_15 */
    CAN3_ORed_IRQn,          /* HAL_IRQ_CAN3_BUS */
    ADC0_IRQn,               /* HAL_IRQ_ADC0 */
    ADC1_IRQn,               /* HAL_IRQ_ADC1 */
    CMU_Pll_IRQn,            /* HAL_IRQ_CMU_PLL */
    CMU_Firc_IRQn,           /* HAL_IRQ_CMU_FIRC */
    CMU_Sosc_IRQn,           /* HAL_IRQ_CMU_SOSC */
    PDB0_IRQn,               /* HAL_IRQ_PDB0 */
    PDB1_IRQn,               /* HAL_IRQ_PDB1 */
    UART0_RxTx_IRQn,         /* HAL_IRQ_UART0_RXTX */
    UART1_RxTx_IRQn,         /* HAL_IRQ_UART1_RXTX */
    UART2_RxTx_IRQn,         /* HAL_IRQ_UART2_RXTX */
    UART3_RxTx_IRQn,         /* HAL_IRQ_UART3_RXTX */
};

static volatile uint32_t s_critical_depth;   /**< 临界区嵌套深度 */
static uint32_t          s_saved_primask;    /**< 首次进入临界区前的 PRIMASK */
static bool              s_inited;           /**< 初始化完成标志 */

/* ── 接口实现 ─────────────────────────────────────────────── */

/** @brief 初始化: 优先级分组 + SysTick 优先级 + 应用 cfg_irq 表(接口见 hal_irq.h) */
void hal_irq_init(void)
{
    uint32_t             i;

    if (s_inited) {
        return;                     /* 幂等 */
    }

    /* 优先级分组: 3 位全抢占 + 0 位子优先 */
    IrqDrv_SetPriorityGrouping(HAL_IRQ_PRIO_GROUP);

    /* SysTick 为负数 IRQn, 走 CMSIS 系统异常优先级寄存器 */
    NVIC_SetPriority(SysTick_IRQn, HAL_IRQ_SYSTICK_PRIO);

    /* 按配置表设置各外设中断优先级（不使能, 使能仍由外设 init 负责） */
    for (i = 0U; i < CFG_IRQ_TABLE_COUNT; i++) {
        IrqDrv_SetPriority((uint16_t)s_irq_id_map[cfg_irq_table[i].id],
                           (uint32_t)cfg_irq_table[i].preempt, 0U);
    }

    s_inited = true;
}

/** @brief 进入临界区: PRIMASK 关中断 + 嵌套计数(接口见 hal_irq.h) */
hal_irq_state_t hal_irq_save(void)
{
    hal_irq_state_t state = (hal_irq_state_t)__get_PRIMASK();

    __disable_irq();
    return state;
}

void hal_irq_restore(hal_irq_state_t state)
{
    __set_PRIMASK((uint32_t)state);
}

void hal_irq_critical_enter(void)
{
    if (s_critical_depth == 0U) {
        s_saved_primask = hal_irq_save();
    }
    s_critical_depth++;
}

/** @brief 退出临界区: 嵌套计数归零才恢复中断(接口见 hal_irq.h) */
void hal_irq_critical_exit(void)
{
    if (s_critical_depth > 0U) {
        s_critical_depth--;
        if (s_critical_depth == 0U) {
            hal_irq_restore(s_saved_primask);
        }
    }
}

/** @brief 使能指定中断(薄转发, 接口见 hal_irq.h) */
void hal_irq_enable(uint16_t irqn)
{
    IrqDrv_EnableIrq(irqn);
}

/** @brief 禁能指定中断(薄转发, 接口见 hal_irq.h) */
void hal_irq_disable(uint16_t irqn)
{
    IrqDrv_DisableIrq(irqn);
}

/** @brief 清除指定中断挂起标志(薄转发, 接口见 hal_irq.h) */
void hal_irq_clear_pending(uint16_t irqn)
{
    IrqDrv_ClearPending(irqn);
}

/** @brief 优先级分组是否在硬件位宽内(接口见 hal_irq.h)
 *  @details PRIGROUP 表示子优先级位数，上限为 __NVIC_PRIO_BITS - 1。
 *           越界值写入 AIRCR 后行为不确定，这里只报告不修正。 */
bool hal_irq_prio_group_valid(void)
{
    return (HAL_IRQ_PRIO_GROUP < (uint32_t)__NVIC_PRIO_BITS);
}
