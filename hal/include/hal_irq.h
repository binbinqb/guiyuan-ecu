/**
 * @file    hal_irq.h
 * @brief   中断管理 HAL — 接口定义（平台无关）
 *
 * @details 职责（刻意保持薄封装, 不做 ISR 注册/调度）:
 *            - @ref hal_irq_init : 一次性 NVIC 优先级分组 + 按 cfg_irq.c 表配置各外设
 *              中断优先级（必须在任何外设中断使能之前调用）;
 *            - 统一临界区: 嵌套计数式 PRIMASK 开关, 防"裸开关在嵌套环境下提前开中断";
 *            - 薄转发: enable / disable / clear_pending, 减少各外设 HAL 的重复样板。
 *
 *          明确不做:
 *            - ISR 注册表/路由/调度（那是 RTOS 的事; 各外设 HAL 用编译期强符号
 *              覆盖向量表是车规认可的做法, 保持现状）;
 *            - 外设级中断使能/禁能的时机管理（由各外设 init/deinit 负责, 局部语义合理）。
 *
 * @note    遵守 MISRA C:2012 规范(Required 规则)。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 */

#ifndef HAL_IRQ_H
#define HAL_IRQ_H

#include "hal_comm.h"

/* ── 类型定义 ─────────────────────────────────────────────── */

/**
 * @brief 平台无关中断 ID(cfg_irq 表用)
 * @details cfg 层铁律禁 include SDK, 表项以本枚举标识中断;
 *          枚举值 -> 具体 IRQn_Type 的映射在 hal_irq_cvm014x.c 适配层完成。
 *          枚举顺序与映射表 s_irq_id_map 严格对齐, 新增中断两处同步。
 */
typedef enum {
    HAL_IRQ_CAN0_MB0_15 = 0,  /**< CAN0 报文缓冲 MB0~15 合并中断 */
    HAL_IRQ_CAN0_BUS,         /**< CAN0 总线/状态合并中断 */
    HAL_IRQ_CAN1_MB0_15,      /**< CAN1 报文缓冲 MB0~15 合并中断 */
    HAL_IRQ_CAN1_BUS,         /**< CAN1 总线/状态合并中断 */
    HAL_IRQ_CAN2_MB0_15,      /**< CAN2 报文缓冲 MB0~15 合并中断 */
    HAL_IRQ_CAN2_BUS,         /**< CAN2 总线/状态合并中断 */
    HAL_IRQ_CAN3_MB0_15,      /**< CAN3 报文缓冲 MB0~15 合并中断 */
    HAL_IRQ_CAN3_BUS,         /**< CAN3 总线/状态合并中断 */
    HAL_IRQ_ADC0,             /**< ADC0 转换完成 */
    HAL_IRQ_ADC1,             /**< ADC1 转换完成 */
    HAL_IRQ_CMU_PLL,          /**< CMU PLL 时钟监测告警 */
    HAL_IRQ_CMU_FIRC,         /**< CMU FIRC 时钟监测告警 */
    HAL_IRQ_CMU_SOSC,         /**< CMU SOSC 时钟监测告警 */
    HAL_IRQ_PDB0,             /**< PDB0 触发 */
    HAL_IRQ_PDB1,             /**< PDB1 触发 */
    HAL_IRQ_UART0_RXTX,       /**< UART0 收发 */
    HAL_IRQ_UART1_RXTX,       /**< UART1 收发 */
    HAL_IRQ_UART2_RXTX,       /**< UART2 收发 */
    HAL_IRQ_UART3_RXTX,       /**< UART3 收发 */

    HAL_IRQ_ID_NUM            /**< 枚举总数(须与 cfg_irq 表项数一致) */
} hal_irq_id_t;

/* ── 接口 ─────────────────────────────────────────────────── */

/**
 * @brief 初始化: 优先级分组(3 位抢占 + 0 子优先, 有效值 0~7) + SysTick 优先级 + 应用 cfg_irq 表
 * @details 幂等; 须在 ShellPort_Init 等一切外设中断使能之前调用。
 */
void hal_irq_init(void);

/**
 * @brief 进入临界区: PRIMASK 关中断 + 嵌套计数
 * @note  可重入, ISR 内调用安全。
 */
void hal_irq_critical_enter(void);

/**
 * @brief 退出临界区: 嵌套计数归零才恢复中断
 */
void hal_irq_critical_exit(void);

/**
 * @brief 使能指定中断(薄转发)
 * @param[in] irqn 非负 IRQn 枚举值
 */
void hal_irq_enable(uint16_t irqn);

/**
 * @brief 禁能指定中断(薄转发)
 * @param[in] irqn 非负 IRQn 枚举值
 */
void hal_irq_disable(uint16_t irqn);

/**
 * @brief 清除指定中断挂起标志(薄转发)
 * @param[in] irqn 非负 IRQn 枚举值
 */
void hal_irq_clear_pending(uint16_t irqn);

#endif /* HAL_IRQ_H */
