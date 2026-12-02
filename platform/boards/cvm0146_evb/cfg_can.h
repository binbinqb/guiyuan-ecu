/**
 * @file    cfg_can.h
 * @brief   板级 CAN 通道配置表(纯数据, 零逻辑)
 *
 * @details 本表只描述 **MCU 侧 FlexCAN 控制器** 的板级参数, 是 CAN 通道唯一的事实源:
 *          - 哪一路 hal_can 实例接到板子上(CAN0/1/2)
 *          - 该路的波特率
 *          - 该路的 RX 滤波表(逐邮箱 ID/掩码/帧类型) / FIFO 使能 / TX 邮箱数
 *          - 上电是否自动启动
 *
 * @section CFG_CAN_SCOPE 职责边界(重要)
 * 本表**不涉及外部 CAN 收发器芯片**(TJA1040/TJA1043/SBC)的任何内容:
 * | 关注点 | 归属 | 说明 |
 * |---|---|---|
 * | 波特率 / MB / FIFO / 滤波 | **本表 cfg_can** | MCU FlexCAN 寄存器级参数 |
 * | MCU CAN 初始化/启停/收发/诊断 | `hal_can`(框架+适配) | 只管 MCU, 管不到片外 |
 * | 收发器 STB/EN/ERR/WAKE 控制 | `hal_can_trcv` + `hal_chip/can` + `cfg_can_trcv` | 片外芯片, 独立子系统 |
 * | 何时进 NORMAL / 何时休眠唤醒 | 未来 **CanSm / CanNm** 协议栈 | 模式仲裁是网络管理的职责 |
 *
 * 一句话: **hal_can 只管 MCU 的 CAN, 片外收发器管不到**。故本表内既无 STB 引脚,
 * 也不持有收发器实例指针——两者在 `cfg_can_trcv.c` 独立成表。
 *
 *          纯表约定(项目铁律): 本文件与 cfg_can.c 内**不允许出现任何函数**,
 *          遍历/调度逻辑一律放在框架层 `hal/can/hal_can.c`。
 *
 * @section CFG_CAN_PINMAP 引脚映射(源自 MCU/pin_mux.xlsx)
 * | 通道 | 网络名 | RX 脚(复用) | TX 脚(复用) |
 * |---|---|---|---|
 * | [0] | CAN0 / CAN通信1 | PTE4 (ALT5) | PTE5 (ALT5) |
 * | [1] | CAN1 / CAN通信2 | PTC6 (ALT3) | PTC7 (ALT3) |
 * | [2] | CAN2 / CAN通信3 | PTE25(ALT3) | PTE24(ALT3) |
 *
 * @note    CAN3(PTA10/PTA11/PTE0) 已**排除**: PTA10 默认 SWJ_TDO_SWO、
 *          PTA11 默认 JTAG_TRST, 切 ALT3 会占用调试口且 pin_mux 表标注 `*` 约束。
 *          SWD 下载口在 PTC4(SWCLKTCK)/PTA4(SWJ_TMS_DIO), 不受本次配置影响。
 *
 * @warning 修改 MB 数量需同时满足硬件约束: FlexCAN 每实例邮箱总数有限,
 *          `rx_filter_num + tx_mb_num` 不得超过实例邮箱上限(本芯片常规 16)。
 *
 * @author  CVM014x BCM 项目
 * @version 2.0.0
 *
 * @ingroup hal_can
 */
#ifndef CFG_CAN_H
#define CFG_CAN_H

#include "hal_can.h"   /* 定义 hal_can_t / hal_can_mb_cfg_t */

/**
 * @defgroup cfg_can CAN 板级配置表
 * @brief MCU 侧 CAN 通道的波特率与 MB/FIFO 配置(纯数据)
 * @ingroup hal_can
 * @{
 */

/** @brief 板级 CAN 通道数量(CAN0/CAN1/CAN2, 不含已排除的 CAN3) */
#define CFG_CAN_COUNT       (1U)

/**
 * @brief CAN 通道配置条目
 * @details 一条 = 板上一路 MCU FlexCAN 控制器。新增通道只需在 cfg_can.c 表尾加一行,
 *          框架层 hal_can_start_all() 会自动接管。
 */
typedef struct {
    const char             *name;     /**< 通道名, 对应原理图 CAN通信1/2/3      */
    hal_can_t              *bus;      /**< 绑定的 CAN 实例(&hal_can0/1/2)       */
    const hal_can_mb_cfg_t *mb;       /**< 波特率 + MB/FIFO/滤波配置, NULL=用默认 */
    uint8_t                 enabled;  /**< 1=hal_can_start_all() 时自动初始化并启动 */
} cfg_can_channel_t;

/** @brief 板级 CAN 通道表(定义在 cfg_can.c) */
extern const cfg_can_channel_t cfg_can_channels[CFG_CAN_COUNT];

/** @} */ /* end of defgroup cfg_can */

#endif /* CFG_CAN_H */
