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
 * @brief 可保存的中断屏蔽状态
 * @details 由 @ref hal_irq_save 返回, 交给 @ref hal_irq_restore 原样恢复。
 */
typedef uint32_t hal_irq_state_t;

/**
 * @brief 保存当前中断屏蔽状态并关中断
 * @return 进入前的状态, 供 @ref hal_irq_restore 使用
 * @note  与 enter/exit 的区别: enter/exit 用嵌套计数, 退出时**无条件**恢复成开中断;
 *        本接口记录原状态, 适用于调用前中断可能已关闭的场合(如 ISR 内)。
 */
hal_irq_state_t hal_irq_save(void);

/**
 * @brief 恢复 @ref hal_irq_save 记录的中断屏蔽状态
 * @param state hal_irq_save 的返回值
 */
void hal_irq_restore(hal_irq_state_t state);

/**
 * @brief 进入临界区: 嵌套计数, 首次进入时记录并关闭中断
 * @note  可重入, ISR 内调用安全。退出时按首次进入前记录的状态恢复。
 */
void hal_irq_critical_enter(void);

/**
 * @brief 退出临界区: 嵌套计数归零才恢复中断
 */
void hal_irq_critical_exit(void);

/**
 * @brief 优先级分组是否在 NVIC 位宽允许范围内
 * @retval true  配置合法
 * @retval false PRIGROUP 超出 __NVIC_PRIO_BITS - 1，写入硬件后行为不确定
 * @note  只报告不修正：分组决定了全部中断的抢占关系，静默改变会掩盖真实问题。
 */
bool hal_irq_prio_group_valid(void);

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
