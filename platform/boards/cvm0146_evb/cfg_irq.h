/**
 * @file    cfg_irq.h
 * @brief   中断优先级配置表 — 接口定义
 *
 * @details 每个用到的可屏蔽中断一条: 平台无关中断 ID + 抢占优先级(数值越小优先级越高)。
 *          中断使能/禁能仍由各外设 HAL 的 init/deinit 负责, 本表只配优先级。
 *          ID → IRQn 映射在 hal_irq_cvm014x.c 适配层, cfg 层零 SDK(架构铁律)。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 */

#ifndef CFG_IRQ_H
#define CFG_IRQ_H

#include "hal_irq.h"     /* hal_irq_id_t(平台无关中断 ID) */

/**
 * @brief 中断优先级配置条目
 */
typedef struct {
    hal_irq_id_t id;    /**< 平台无关中断 ID */
    uint8_t preempt;    /**< 抢占优先级 0~7(本芯片仅 3 位优先级位), 数值越小优先级越高 */
} hal_irq_cfg_t;

/** @brief 中断优先级配置表(定义见 cfg_irq.c), 表项数 = @ref CFG_IRQ_TABLE_COUNT */
extern const hal_irq_cfg_t cfg_irq_table[];

/** @brief 配置表项数(extern 数组无法在头文件用 sizeof 求表长, 用显式宏) */
#define CFG_IRQ_TABLE_COUNT (19U)

#endif /* CFG_IRQ_H */
