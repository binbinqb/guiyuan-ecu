/**
 * @file    cfg_irq.c
 * @brief   中断优先级配置表 — CVM014x
 *
 * @details 优先级分配原则（3 位全抢占, 数值越小优先级越高, 范围 0~7）:
 *
 *          | 中断源              | 优先级 | 理由 |
 *          |---------------------|--------|------|
 *          | CAN0~3 报文/状态    | 0~1    | 总线通信实时性最高 |
 *          | CMU 时钟监测告警    | 2      | 时钟异常需及时响应 |
 *          | ADC0/1 转换完成     | 2      | 采样数据时效 |
 *          | PDB0/1 触发         | 3      | ADC 硬件触发链 |
 *          | SysTick 1ms 时基    | 4      | 见下方 @warning |
 *          | UART0~3 收发        | 5      | 调试/低速通信, 可被以上打断 |
 *
 * @note    - 表项用平台无关 hal_irq_id_t, 不出现 SDK 的 IRQn 枚举(架构铁律);
 *          - ID → IRQn 的映射见 hal_irq_cvm014x.c;
 *          - SysTick 为负数 IRQn, 不进本表(由 hal_irq_cvm014x.c 单独处理)。
 *
 * @warning **迁移 FreeRTOS 时必须整体复核本优先级体系**。SysTick 现行值 4
 *          （设计意图"高于 UART(5)、低于 ADC(2)"）在裸机协作式轮询下成立;
 *          但 FreeRTOS 要求 SysTick 与 PendSV **同为最低优先级(7)**,
 *          否则调度器会被外设中断打断。该值定义在 hal_irq_cvm014x.c 的
 *          @c HAL_IRQ_SYSTICK_PRIO , 迁移时一并调整。
 *          详见 framework-doc/40-模块设计/M01_调度决策_裸机期不引入调度器.md §4.1。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 */

#include "cfg_irq.h"

/* ── 配置表 ───────────────────────────────────────────────── */

/** @brief 中断优先级配置表（表项数须与 @ref CFG_IRQ_TABLE_COUNT 一致） */
const hal_irq_cfg_t cfg_irq_table[CFG_IRQ_TABLE_COUNT] = {
    /* CAN0: 报文中断最高, 状态中断次之 */
    { HAL_IRQ_CAN0_MB0_15, 0U },
    { HAL_IRQ_CAN0_BUS,    1U },
    /* CAN1 */
    { HAL_IRQ_CAN1_MB0_15, 0U },
    { HAL_IRQ_CAN1_BUS,    1U },
    /* CAN2 */
    { HAL_IRQ_CAN2_MB0_15, 0U },
    { HAL_IRQ_CAN2_BUS,    1U },
    /* CAN3 */
    { HAL_IRQ_CAN3_MB0_15, 0U },
    { HAL_IRQ_CAN3_BUS,    1U },
    /* ADC 转换完成 */
    { HAL_IRQ_ADC0,        2U },
    { HAL_IRQ_ADC1,        2U },
    /* CMU 时钟监测告警 */
    { HAL_IRQ_CMU_PLL,     2U },
    { HAL_IRQ_CMU_FIRC,    2U },
    { HAL_IRQ_CMU_SOSC,    2U },
    /* PDB 触发（ADC 已改软件触发, 暂不使用; 保留优先级供后续硬件触发方案启用） */
    { HAL_IRQ_PDB0,        3U },
    { HAL_IRQ_PDB1,        3U },
    /* UART 收发 */
    { HAL_IRQ_UART0_RXTX,  5U },
    { HAL_IRQ_UART1_RXTX,  5U },
    { HAL_IRQ_UART2_RXTX,  5U },
    { HAL_IRQ_UART3_RXTX,  5U },
};
