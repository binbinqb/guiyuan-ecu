/**
 * @file    cfg_can.c
 * @brief   CVM0146 EVB CAN 通道配置表(纯数据)
 *
 * 只登记板载 CAN 通信 1(CAN0, PTE4/PTE5 复用 ALT5, 500 kbit/s)。
 * CAN1~CAN3 本阶段不注册: 台架只把 CAN0 接到 Kvaser。
 *
 * RX 滤波表按"MB 下标即邮箱号"配置, 表长等于 RX 邮箱数;
 * mask=0 表示全收不过滤, 便于 bring-up 抓包。
 */

#include "autoconfig.h"
#include "cfg_can.h"

/* CAN0 RX 滤波表: MB0~3 收标准帧, MB4~9 收 29 位扩展帧, 全部不过滤。 */
static const hal_can_mb_filter_t s_rx_can0[10U] = {
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_EXT },
};

/* CAN0: 500 kbit/s, 10 个 RX 邮箱 + 2 个 TX 邮箱(双缓冲)。 */
static const hal_can_mb_cfg_t s_mb_can0 = {
    .rx_filter     = s_rx_can0,
    .rx_filter_num = 10U,
#if defined(CONFIG_CAN0_RX_FIFO)
    .fifo_enable   = true,
#else
    .fifo_enable   = false,
#endif
    .tx_mb_num     = 2U,
    .baudrate      = 500000U,
};

const cfg_can_channel_t cfg_can_channels[CFG_CAN_COUNT] = {
    {   /* [0] CAN0 — PTE4/PTE5 复用 ALT5, 收发器 STB 由 gpio_CAN0_STB 控制 */
        .name    = "CAN0",
        .bus     = &hal_can0,
        .mb      = &s_mb_can0,
        .enabled = 1U,
    },
};
