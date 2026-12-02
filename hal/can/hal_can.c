/**
 * @file    hal_can.c
 * @brief   CAN 框架层 — MCU 侧通道批量调度
 *
 * @details 本文件是 CAN 的框架层(hal_can.c), 职责是"遍历 cfg_can 表批量操作 MCU
 *          FlexCAN 控制器", 使应用层不必直接引用 cfg 表:
 *          - start_all / stop_all : 遍历使能通道, 注入 MB 配置后 init + start / stop;
 *          - start_ch  / stop_ch  : 按下标启停单通道;
 *          - poll_all             : 主循环遍历所有 bus 调 poll(分发接收帧到回调);
 *          - send_ch              : 按下标发一帧;
 *          - get_ch / get_ch_name / get_ch_mb / get_ch_count : 只读访问器(供 cmd 层)。
 *
 * @section HAL_CAN_C_SCOPE 职责边界(重要)
 * 本文件**只管 MCU 侧 FlexCAN**, 完全不感知片外收发器:
 * | 关注点 | 归属 |
 * |---|---|
 * | 波特率 / MB / FIFO / 滤波数据 | `cfg_can.c`(纯表) |
 * | init / start / stop / send / poll | 本文件 + 适配层 `hal_canX_cvm014x.c` |
 * | 收发器 STB/EN/ERR/WAKE | `hal_can_trcv` + `hal_chip/can`(独立子系统) |
 * | 何时拉 NORMAL / 何时休眠 | 未来 `CanSm` / `CanNm` 协议栈 |
 *
 * 因此本文件**不 include hal_can_trcv.h**: 收发器进 NORMAL 是调用方(bring-up 期是 main,
 * 量产期是 CanSm)在调 hal_can_start_all() 之前/之后自行安排的事。
 *
 * @warning 本文件是 hal/can 目录下唯一 include cfg_can.h 的地方;
 *          公共接口 hal_can.h 保持零 SDK、零 cfg 依赖。
 *
 * @author  CVM014x BCM 项目
 * @version 2.0.0
 *
 * @ingroup hal_can
 */

#include "hal_can.h"
#include "cfg_can.h"
#include "hal_reset.h"   /* 外设模块软复位(R-3 移交场景: 跳转前复位 CAN 外设) */

/**
 * @brief 启动所有使能的 CAN 通道(仅 MCU 侧)
 * @details 对每个 enabled 通道: 先注入 cfg 的波特率/MB 配置(mb_cfg), 再 init + start。
 *          单通道失败不中断, 最后统一返回错误, 避免一路挂掉拖死整个启动。
 * @retval HAL_OK 全部成功；@ref HAL_ERR_HARDWARE 至少一个失败
 * @note   应在 hal_gpio_init() 之后调用(引脚已配复用)。
 * @warning 本函数不操作片外收发器: 若收发器仍在 STANDBY, 总线上不会有电平变化。
 *          bring-up 期请先调 hal_can_trcv_init_all() + hal_can_trcv_set_all_mode(NORMAL)。
 */
hal_status_t hal_can_start_all(void)
{
    uint8_t      i;
    hal_status_t ret = HAL_OK;

    for (i = 0U; i < CFG_CAN_COUNT; i++) {
        const cfg_can_channel_t *ch = &cfg_can_channels[i];

        if ((ch->bus == NULL) || (ch->enabled == 0U)) {
            continue;
        }
        /* 注入 MB/FIFO/波特率配置到 bus 对象(适配层 init 时读取, NULL 则走默认) */
        ch->bus->mb_cfg = ch->mb;

        if (hal_can_init(ch->bus) != HAL_OK) {
            ret = HAL_ERR_HARDWARE;
            continue;   /* init 失败无需再 start */
        }
        if (hal_can_start(ch->bus) != HAL_OK) {
            ret = HAL_ERR_HARDWARE;
        }
    }
    return ret;
}

/**
 * @brief 停止所有使能的 CAN 通道(仅 MCU 侧, 关中断)
 * @retval HAL_OK 全部成功；@ref HAL_ERR_HARDWARE 至少一个失败
 * @note   片外收发器不受影响; 需要一并低功耗时由调用方另调 hal_can_trcv_set_all_mode()。
 */
hal_status_t hal_can_stop_all(void)
{
    uint8_t      i;
    hal_status_t ret = HAL_OK;

    for (i = 0U; i < CFG_CAN_COUNT; i++) {
        const cfg_can_channel_t *ch = &cfg_can_channels[i];

        if ((ch->bus == NULL) || (ch->enabled == 0U)) {
            continue;
        }
        if (hal_can_stop(ch->bus) != HAL_OK) {
            ret = HAL_ERR_HARDWARE;
        }
    }
    return ret;
}

/**
 * @brief 控制器实例号 → hal_reset 模块号
 * @param[in] inst 硬件实例号(@ref hal_obj_t.instance, 由各适配层实例定义时填)
 * @return 对应模块号; 未知实例返回 @ref HAL_RESET_MOD_NUM(越界值, 调用方按失败处理)
 * @note   用显式 switch 而非算术运算: ①避免"枚举与整数混用"(MISRA);
 *         ②实例号与模块号的对应关系在编译期完全可见;
 *         ③**不依赖 cfg_can 的表顺序**(不再假设"第 n 项就是 CANn")。
 */
static hal_reset_module_t can_reset_mod_of(uint8_t inst)
{
    hal_reset_module_t mod;

    switch (inst)
    {
    case 0U:
        mod = HAL_RESET_MOD_CAN0;
        break;
    case 1U:
        mod = HAL_RESET_MOD_CAN1;
        break;
    case 2U:
        mod = HAL_RESET_MOD_CAN2;
        break;
    case 3U:
        mod = HAL_RESET_MOD_CAN3;
        break;
    default:
        mod = HAL_RESET_MOD_NUM;    /* 越界: hal_reset_module 会以 HAL_ERR_PARAM 拒绝 */
        break;
    }
    return mod;
}

/**
 * @brief 复位所有已初始化的 CAN 外设(见 hal_can.h 契约)
 * @details 顺序: 先 stop(关邮箱中断) → 再模块级软复位(APC) → 最后标回未初始化态。
 *          先关中断是必要的: 模块复位期间若邮箱中断仍使能, 可能触发取指/寄存
 *          器访问, 在复位中的外设上产生不确定行为。
 */
hal_status_t hal_can_soft_reset_all(void)
{
    uint8_t      i;
    hal_status_t ret = HAL_OK;

    for (i = 0U; i < CFG_CAN_COUNT; i++) {
        hal_can_t          *bus = cfg_can_channels[i].bus;
        hal_reset_module_t  mod;

        /* 只动"已被初始化过"的实例: 未用通道保持原样(其时钟门可能都未开) */
        if ((bus == NULL) || (bus->initialized == 0U)) {
            continue;
        }
        mod = can_reset_mod_of(bus->obj.instance);
        if (mod == HAL_RESET_MOD_NUM) {
            /* 实例号越界(配置错误): 不复位, 但必须报错留痕 */
            ret = HAL_ERR_HARDWARE;
            continue;
        }
        (void)hal_can_stop(bus);
        if (hal_reset_module(mod) != HAL_OK) {
            ret = HAL_ERR_HARDWARE;
        }
        /* 复位后寄存器已回默认值: 实例状态必须同步, 否则后续 poll/send
         * 会在"已复位但标记仍有效"的外设上操作 */
        bus->initialized = 0U;
        bus->started     = 0U;
    }
    return ret;
}

/**
 * @brief 启动指定通道(仅 MCU 侧)
 * @param idx 通道下标(0~CFG_CAN_COUNT-1)
 * @details 未初始化过的通道会先注入 mb_cfg 并 init, 再 start(可重复调用)。
 * @retval HAL_OK / @ref HAL_ERR_PARAM 下标越界或该通道无 bus / 来自 init/start 的错误码
 */
hal_status_t hal_can_start_ch(uint8_t idx)
{
    const cfg_can_channel_t *ch;

    if (idx >= CFG_CAN_COUNT) {
        return HAL_ERR_PARAM;
    }
    ch = &cfg_can_channels[idx];
    if (ch->bus == NULL) {
        return HAL_ERR_PARAM;
    }
    if (ch->bus->initialized == 0U) {
        ch->bus->mb_cfg = ch->mb;
        if (hal_can_init(ch->bus) != HAL_OK) {
            return HAL_ERR_HARDWARE;
        }
    }
    return hal_can_start(ch->bus);
}

/**
 * @brief 停止指定通道(仅 MCU 侧)
 * @param idx 通道下标(0~CFG_CAN_COUNT-1)
 * @retval HAL_OK / @ref HAL_ERR_PARAM / 来自 stop 的错误码
 */
hal_status_t hal_can_stop_ch(uint8_t idx)
{
    if (idx >= CFG_CAN_COUNT) {
        return HAL_ERR_PARAM;
    }
    if (cfg_can_channels[idx].bus == NULL) {
        return HAL_ERR_PARAM;
    }
    return hal_can_stop(cfg_can_channels[idx].bus);
}

/**
 * @brief 主循环: 遍历所有通道的 bus 调 poll(分发接收帧到已注册回调)
 * @note   空队列/未启动的 bus 调用 poll 安全(仅空转)。
 */
void hal_can_poll_all(void)
{
    uint8_t i;

    for (i = 0U; i < CFG_CAN_COUNT; i++) {
        hal_can_t *bus = cfg_can_channels[i].bus;
        if (bus != NULL) {
            hal_can_poll(bus);
        }
    }
}

/**
 * @brief 按通道下标发一帧
 * @param idx    通道下标
 * @param frame  待发帧(不得为 NULL)
 * @retval HAL_OK / @ref HAL_ERR_PARAM / 来自 hal_can_send 的错误码
 */
hal_status_t hal_can_send_ch(uint8_t idx, const hal_can_frame_t *frame)
{
    if ((idx >= CFG_CAN_COUNT) || (frame == NULL)) {
        return HAL_ERR_PARAM;
    }
    if (cfg_can_channels[idx].bus == NULL) {
        return HAL_ERR_PARAM;
    }
    return hal_can_send(cfg_can_channels[idx].bus, frame);
}

/**
 * @brief 取指定通道的 bus 实例
 * @param idx 通道下标
 * @return bus 指针; 越界或未配置返回 NULL
 * @note   供 cmd/诊断层遍历用, 避免上层 include cfg_can.h。
 */
hal_can_t *hal_can_get_ch(uint8_t idx)
{
    if (idx >= CFG_CAN_COUNT) {
        return NULL;
    }
    return cfg_can_channels[idx].bus;
}

/**
 * @brief 取指定通道名(cfg 表中的板级网络名)
 * @param idx 通道下标
 * @return 通道名; 越界或未命名返回 "?"
 */
const char *hal_can_get_ch_name(uint8_t idx)
{
    if ((idx >= CFG_CAN_COUNT) || (cfg_can_channels[idx].name == NULL)) {
        return "?";
    }
    return cfg_can_channels[idx].name;
}

/** @brief 取板级通道总数 */
uint8_t hal_can_get_ch_count(void)
{
    return (uint8_t)CFG_CAN_COUNT;
}

/**
 * @brief 取指定通道的 MB/波特率配置(只读)
 * @param idx 通道下标
 * @return 配置指针; 越界或未配置返回 NULL(表示走适配层默认)
 */
const hal_can_mb_cfg_t *hal_can_get_ch_mb(uint8_t idx)
{
    if (idx >= CFG_CAN_COUNT) {
        return NULL;
    }
    return cfg_can_channels[idx].mb;
}
