/**
 * @file    cfg_uart.c
 * @brief   UART 通道配置表(CVM0146 EVB)
 *
 * 只登记板载 USB 转 UART 使用的 UART2(PTD17=RX, PTE12=TX, 115200-8N1),
 * 作为 hal_sh 的命令入口。UART0/1/3 引脚未引出, 不登记。
 *
 * 引脚在 cfg_gpio.c 用 EXPORT_GPIO 注册 ALT 复用, 本表不动引脚。
 */

#include "cfg_uart.h"

const cfg_uart_channel_t cfg_uart_channels[] = {
    {   /* UART2 — hal_sh Shell 入口 */
        .name = "UART2",
        .uart = &hal_uart2,
        .cfg  = HAL_UART_CFG_DEF,
    },
};

const uint8_t cfg_uart_channel_count =
    (uint8_t)(sizeof(cfg_uart_channels) / sizeof(cfg_uart_channels[0]));
