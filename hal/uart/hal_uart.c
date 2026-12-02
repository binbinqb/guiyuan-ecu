/**
 * @file    hal_uart.c
 * @brief   UART 框架层 — 遍历 cfg_uart 表批量初始化所有通道
 *
 * @details 本文件是 UART 的框架层(hal_*.c), 职责只有一个: 遍历
 *          cfg_uart_channels[] 配置表, 依次调用每个通道的 hal_uart_init()。
 *
 *          带来的收益:
 *          - 应用层(main)只调 hal_uart_start(), 不直接引用 cfg 表
 *            (遵守"应用层 → 通用服务 → 公共接口 hal_*.h → 框架层 → 适配层 → cfg"的单向依赖)
 *          - 新增一路 UART 只需在 cfg_uart.c 表里加一行, main 不动
 *
 * @note    cfg 层必须是**纯数据表**, 不允许出现 for 循环与驱动调用(项目铁律)。
 *
 * @warning 本文件是 hal/uart 目录下唯一 include cfg_uart.h 的地方(命令文件
 *          hal_uart_cmd.c 亦引用 cfg 表, 用于逐通道诊断);
 *          公共接口 hal_uart.h 保持零 SDK, 真正的硬件初始化在适配层
 *          hal_uartN_cvm014x.c(vtable 实现)。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_uart
 */

#include "hal_uart.h"
#include "cfg_uart.h"

/**
 * @brief 按 cfg_uart_channels[] 表初始化所有 UART 通道
 *
 * 依次调用每个通道的 hal_uart_init(uart, cfg)。
 * 单个通道失败**不中断**, 继续初始化其余通道, 最后统一返回错误,
 * 避免一路 UART 挂掉就拖死整个启动流程。
 *
 * @retval HAL_OK           全部通道初始化成功
 * @retval HAL_ERR_HARDWARE 至少一个通道初始化失败(典型: 时钟使能失败)
 *
 * @pre hal_gpio_init() 已执行(UART 引脚已配 ALT 复用)
 * @note UART2 是 hal_sh Shell 入口, main 中须先本函数再 hal_sh_port_init()。
 *       重复调用是安全的: 底层已 init 的通道返回 ALREADY_INIT, 不破坏硬件。
 */
hal_status_t hal_uart_start(void)
{
    uint8_t      i;
    hal_status_t ret = HAL_OK;

    for (i = 0U; i < cfg_uart_channel_count; i++) {
        const cfg_uart_channel_t *ch = &cfg_uart_channels[i];

        if (ch->uart == NULL) {
            continue;
        }

        if (hal_uart_init(ch->uart, &ch->cfg) != HAL_OK) {
            ret = HAL_ERR_HARDWARE;   /* 记错但继续, 其余通道照常初始化 */
        }
    }

    return ret;
}
