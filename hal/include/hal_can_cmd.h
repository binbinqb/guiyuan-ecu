/**
 * @file    hal_can_cmd.h
 * @brief   CAN Shell 调试命令公共接口
 *
 * @details 本头仅暴露一个 attach 函数: 把后台 sniffer 回调注册到各 CAN 通道,
 *          使 `can recv` 能从持续缓冲中读取历史帧。其余命令函数经 `hal_sh_cmd`
 *          段自动注册, 无需在本头声明。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_can
 */
#ifndef HAL_CAN_CMD_H
#define HAL_CAN_CMD_H

#include "hal_comm.h"
#include "hal_can.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 注册 CAN 调试 sniffer 回调到所有通道(仅调用一次)
 * @details 把 @ref hal_can_cmd 内部的帧捕获回调注册为各通道 RX 消费者之一,
 *          此后到达的帧会持续落入模块内 ring 缓冲, `can recv` 从中取出打印。
 *          重复调用幂等(回调去重由 @ref hal_can_set_rx_callback 保证)。
 * @retval HAL_OK 成功
 * @note   应在 @ref hal_can_start_all 之后、主循环之前调用一次。
 */
hal_status_t hal_can_cmd_attach(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CAN_CMD_H */
