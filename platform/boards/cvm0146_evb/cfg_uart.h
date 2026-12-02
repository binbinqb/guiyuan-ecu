/**
 * @file    cfg_uart.h
 * @brief   UART 通道配置表(CVM014x)
 *
 * 设计约定(镜像 cfg_i2c 分层):
 *   - 每路 UART 对应一个硬件实例, 一份 hal_uart_t
 *   - cfg_uart_channels[] 表定义所有可用通道, hal_uart_start() 遍历表初始化
 *   - 新增通道只需在表中添加一行
 *   - 本文件只有**纯数据表**, 不含任何逻辑(铁律: cfg 层禁 if/switch/驱动)
 *   - UART 引脚(TX/RX 的 ALT 复用)在 cfg_gpio.c 用 EXPORT_GPIO 注册
 *   - 遵守 MISRA C:2012 规范(Required 规则)
 */
#ifndef CFG_UART_H
#define CFG_UART_H

#include <stdint.h>
#include "hal_uart.h"

/* 单条 UART 通道配置 */
typedef struct {
    const char      *name;   /* 通道名(调试/日志用)          */
    hal_uart_t      *uart;   /* 指向 hal_uart_t 实例         */
    hal_uart_cfg_t   cfg;    /* 通道参数(波特率/模式/流控)   */
} cfg_uart_channel_t;

/* ── UART 配置表(定义在 cfg_uart.c) ────────────────────── */
extern const cfg_uart_channel_t cfg_uart_channels[];
extern const uint8_t cfg_uart_channel_count;

/* 本文件只有数据表, 不提供任何 API。
 * 遍历初始化在 Src/hal/uart/hal_uart.c(框架层), 应用层经 hal_uart_start() 调用。 */

#endif /* CFG_UART_H */
