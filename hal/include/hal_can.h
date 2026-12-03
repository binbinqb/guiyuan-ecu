/**
 * @file    hal_can.h
 * @brief   CAN 通道抽象层 — 平台无关接口（OO 三件套）
 *
 * @details 本头定义 CAN 通道接口，采用统一的 C 语言对象模型：
 *          - 对象 @ref hal_can_t：首两成员 @ref hal_obj_t + vtable 指针，冻结；
 *          - 方法表 @ref hal_can_ops_t：共享 const vtable（Linux file_operations 风格）；
 *          - inline 包装（hal_can_send 等）：应用层唯一入口，只调 self->ops->xxx。
 *
 * @section HAL_CAN_FILES 文件清单
 * | 文件 | 职责 |
 * |---|---|
 * | `hal_can.h`                  | 本头文件, 定义 API 与数据结构 |
 * | `hal/can/hal_can0_cvm014x.c` | FlexCAN0 实例(外部 CAN3 总线: 开关/诊断/NM) |
 * | `hal/can/hal_can1_cvm014x.c` | FlexCAN1 实例(外部 CAN1 总线: 车身/J1939) |
 * | `hal/can/hal_can2_cvm014x.c` | FlexCAN2 实例(预留) |
 * | `hal/can/hal_can3_cvm014x.c` | FlexCAN3 实例(预留) |
 *
 * @section HAL_CAN_USAGE 使用流程(以 hal_can0 为例)
 * @code
 *   hal_can_init(&hal_can0);                        // 初始化 FlexCAN 硬件
 *   hal_can_set_rx_callback(&hal_can0, my_cb);      // 注册接收回调
 *   hal_can_start(&hal_can0);                       // 进入正常模式
 *   // 主循环周期调用 hal_can_poll(&hal_can0) 分发接收帧
 *   hal_can_send(&hal_can0, &frame);                // 发送一帧
 * @endcode
 *
 * @section HAL_CAN_RX 接收机制
 *   - 硬件 RX 邮箱中断收到帧后先入 lwrb 软件队列(ISR 上下文)；
 *   - 主循环调用 poll() 出队并回调上层, 避免回调在中断里执行；
 *   - 队列满时丢弃新到帧，保留已入队的帧。
 *
 * @note    本头零 SDK 依赖；应用层/中间层只 include 本文件即可。
 * @warning 私有字段禁止外部直接读写, 统一通过 inline 包装或 get_diag 访问。
 *
 * @author  CVM014x BCM 项目
 * @version 1.2.0
 *
 * @ingroup hal_can
 */
#ifndef HAL_CAN_H
#define HAL_CAN_H

#include "hal_comm.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup hal_can CAN 通道抽象层
 * @brief 统一对象 + vtable + inline 包装的 CAN 通道接口
 * @ingroup hal_comm
 * @{
 */

/** @brief 帧最大数据长度(经典 CAN 为 8 字节) */
#define HAL_CAN_MAX_DLC        8U
/** @brief 接收软件队列深度(单位:帧)
 *  @details 帧由 RX 中断（`can_rx_isr_collect`）直接入队，本队列即接收主缓冲；
 *           队列满时丢弃新到帧，并计入 `diag.rx_drop_count`。
 *  @note    **本值目前未经证据支持需要增大**：2026-09-17 刷写排障中曾假设
 *           "UDS 大块下载丢帧因队列过浅"，将其由 32 调到 128（≈32ms→128ms
 *           突发余量）后**现象完全未变**（同位置、同 NRC），故回退为 32。
 *           实测真因在**上位机侧**：块内偶发 >100ms 停顿触发 ECU 的 ISO-TP
 *           连续帧接收超时 N_Cr（详见 `CVM0146_刷写实测与27启动延时缺陷`）。
 *           若将来要通过本值取证，请先读 `diag.rx_drop_count` —— 有计数才说明
 *           丢在软件队列；无计数则问题不在本层。 */
#define HAL_CAN_RX_QUEUE_LEN   32U
/** @brief 接收回调槽数: 允许多个消费者(dbc 解包 / shell 打印 / 应用) */
#define HAL_CAN_RX_CB_MAX      4U
/** @brief 标准帧 ID 最大值(11 位) */
#define HAL_CAN_ID_MAX_STD     0x7FFU
/** @brief 扩展帧 ID 最大值(29 位, 发送参数校验用) */
#define HAL_CAN_ID_MAX_EXT     0x1FFFFFFFU

/** @brief CAN 帧 ID 类型 */
typedef enum {
    HAL_CAN_ID_STD = 0,   /**< 标准帧(11 位 ID) */
    HAL_CAN_ID_EXT = 1,   /**< 扩展帧(29 位 ID) */
} hal_can_id_type_t;

/** @brief CAN 报文帧 */
typedef struct {
    uint32_t          id;        /**< 报文 ID(11 位或 29 位) */
    hal_can_id_type_t id_type;   /**< ID 类型: 标准帧/扩展帧 */
    uint8_t           dlc;       /**< 数据长度(字节) */
    uint8_t           data[HAL_CAN_MAX_DLC]; /**< 数据载荷 */
    uint16_t          tx_handle;    /**< 发送时调用方填写, TX 完成回调原样带回; 0=不关心 */
    uint32_t          timestamp_ms; /**< 接收时刻(ms), 收帧时由驱动填写; 发送时忽略 */
} hal_can_frame_t;

/**
 * @brief RX 邮箱滤波表项(每项 = 一个 RX 邮箱, 由 cfg_can 静态配置)
 * @details FlexCAN 收帧后按 RXIMR 掩码与本项预置 ID 比对: bit=1 要求该位匹配,
 *          bit=0 无关 —— mask=0 即全收不过滤(按 IDE 位自动匹配帧类型)。
 *          滤波表第 i 项分配给 MB_i(下标即邮箱号)。
 */
typedef struct {
    uint32_t          id;      /**< 预置 ID(11 位或 29 位, 与 mask 配合过滤) */
    uint32_t          mask;    /**< 验收掩码(RXIMR 语义: bit=1 必须匹配预置 ID, 0=全收不过滤) */
    hal_can_id_type_t id_type; /**< 该邮箱接收的帧类型: 标准帧/扩展帧 */
} hal_can_mb_filter_t;

/**
 * @brief 每通道 MB/FIFO 配置(数据驱动, 由 cfg_can 提供)
 * @details RX 滤波以"滤波表"为唯一事实源: cfg_can 配好逐邮箱的 ID/掩码/帧类型,
 *          适配层 init 时原样取用(表第 i 项 = MB_i, 不做布局计算);
 *          TX 邮箱号 = rx_filter_num 起(双缓冲轮换), 波特率随本结构一并下发。
 */
typedef struct {
    const hal_can_mb_filter_t *rx_filter;   /**< RX 滤波表(第 i 项 = MB_i, 不得为 NULL) */
    uint8_t  rx_filter_num;   /**< RX 滤波表项数 = RX 邮箱总数(1~14, 留 2 给 TX) */
    bool     fifo_enable;     /**< 是否用硬件 FIFO(替代 MB 接收) */
    uint8_t  tx_mb_num;       /**< 发送邮箱数(常规 2, 双缓冲) */
    uint32_t baudrate;        /**< 波特率(如 500000) */
} hal_can_mb_cfg_t;

/**
 * @brief 接收回调
 * @param controller 硬件控制器实例号
 * @param frame      接收到的帧(栈上临时, 回调内立即消费)
 * @details 在主循环 poll() 上下文调用；可注册多个(≤ HAL_CAN_RX_CB_MAX)，
 *          重复注册同一回调忽略, 槽满忽略。每个消费者各占一槽互不覆盖。
 */
typedef void (*hal_can_rx_callback_t)(uint8_t controller,
                                      const hal_can_frame_t *frame);

/**
 * @brief 发送结果回调
 * @param controller 硬件控制器实例号
 * @param tx_handle  发送时 hal_can_frame_t.tx_handle 的值, 原样带回
 * @param result     HAL_OK=已上总线; HAL_ERR_CAN_BUS_OFF=bus-off 取消;
 *                   HAL_ERR_NOT_READY=控制器停止时取消
 * @details 契约: 每个被 send() 受理(HAL_OK)的请求, 有且仅有一次本回调 ——
 *          正常完成、bus-off 取消、stop 取消都算。上层据此推进 ISO-TP 连续帧,
 *          不必依赖 N_As 超时兜底。
 *          TX 邮箱未开中断, 完成由 poll()/send() 轮询检测, 故本回调运行在
 *          调用上下文而非中断, 可以安全地再次调用 hal_can_send()。
 */
typedef void (*hal_can_tx_callback_t)(uint8_t controller, uint16_t tx_handle,
                                      hal_status_t result);

/** @brief 通道诊断统计信息 */
typedef struct {
    uint32_t     rx_count;          /**< 成功入队接收帧数 */
    uint32_t     rx_drop_count;     /**< 丢弃帧数(队列满/FIFO 溢出) */
    uint32_t     tx_count;          /**< 发送受理帧数(SDK 请求已提交, 不代表上总线) */
    uint32_t     tx_done_count;     /**< 发送完成帧数(总线发出且收到 ACK, 官方语义) */
    uint32_t     tx_busy_count;     /**< 发送忙次数(所有 TX 邮箱均被占用) */
    uint32_t     busoff_count;      /**< 进入 bus-off 次数(错误 ISR 统计) */
    uint32_t     error_count;       /**< 错误事件次数 */
    uint32_t     last_error_event;  /**< 最近一次错误事件(1=发生过错误) */
    uint32_t     last_error_status; /**< 最近一次错误状态字(硬件位图) */
    hal_status_t last_error;        /**< 最近一次错误码(统一, 与 i2c/spi 对齐) */
    uint32_t     mcr_snap;          /**< 寄存器快照: MCR 原始值(引擎死因判据, 初始化及 Bus-Off 时抓取) */
    uint32_t     ctrl1_snap;        /**< 寄存器快照: CTRL1 原始值(bit13=CLKSRC, 含位时序) */
    uint32_t     iflag1_snap;       /**< 寄存器快照: IFLAG1 原始值(MB 完成标志位图) */
    uint32_t     ecr_snap;          /**< 寄存器快照: ECR 原始值(bit7:0=TEC/bit15:8=REC 错误计数) */
    uint32_t     esr1_snap;         /**< 寄存器快照: ESR1 原始值(FLTCONF 状态 + 错误类型标志) */
    uint8_t      snap_valid;        /**< 快照有效标志(0=未抓取, 1=已抓取一次) */
    uint32_t     tx_cancel_count;   /**< Bus-Off 恢复时取消的发送帧数 */
} hal_can_diag_t;

/** @brief 通道关键寄存器实时快照(原始值, 位域分解由 cmd 层 'can reg' 负责) */
typedef struct {
    uint32_t mcr;      /**< MCR: MDIS(31)/FRZ(30)/HALT(28)/NOTRDY(27)/FRZACK(24)/MAXMB(6:0) */
    uint32_t ctrl1;    /**< CTRL1: PRESDIV(31:24)/段时序/CLKSRC(13)/ERRMSK(14)/LPB(12) */
    uint32_t cbt;      /**< CBT: FD 位时序(经典 CAN 时序在 CTRL1) */
    uint32_t ecr;      /**< ECR: bit15:8=REC 接收错误计数, bit7:0=TEC 发送错误计数 */
    uint32_t esr1;     /**< ESR1: FLTCONF(5:4)/BOFFINT(2)/ERRINT(1)/各类错误标志 */
    uint32_t iflag1;   /**< IFLAG1: 邮箱完成标志位图(bit n = MBn, 仅覆盖 MB0~31) */
    uint32_t iflag2;   /**< IFLAG2(reg1): MB32~63 完成标志位图 —— TX MB34~37 的完成标志在此! */
    uint32_t imask1;   /**< IMASK1: 邮箱中断使能位图 */
    uint32_t rxmgmask; /**< RXMGMASK: 接收全局掩码 */
    uint32_t tx_cs[2];   /**< TX 邮箱 CS 字原始值(CODE[27:24]/IDE(21)/RTR(20)/DLC(19:16)) */
    uint32_t tx_id[2];   /**< TX 邮箱 ID 字原始值 */
    uint8_t  tx_mbno[2]; /**< 两个 TX 邮箱的实际 MB 号(诊断定位用) */
} hal_can_regs_t;

/** @brief CAN 对象前向声明 */
typedef struct hal_can hal_can_t;

/**
 * @brief CAN 方法表（vtable，共享 const）
 * @details 所有实例共用一张方法表；新增方法只能追加在末尾，字段顺序冻结。
 *          每个函数指针的首参均为对象自身 @p self。
 */
typedef struct hal_can_ops {
    /** @brief 初始化硬件(MB 邮箱配置 + 位时序)
     *  @param self 对象
     *  @retval HAL_OK 成功；@ref HAL_ERR_HARDWARE 时钟异常 */
    hal_status_t (*init)(hal_can_t *self);
    /** @brief 反初始化, 关闭中断并清状态 */
    hal_status_t (*deinit)(hal_can_t *self);
    /** @brief 启动控制器, 进入正常模式并开中断
     *  @retval HAL_OK / @ref HAL_ERR_NOT_INIT */
    hal_status_t (*start)(hal_can_t *self);
    /** @brief 停止控制器, 关闭中断
     *  @retval HAL_OK / @ref HAL_ERR_NOT_INIT */
    hal_status_t (*stop)(hal_can_t *self);
    /** @brief 非阻塞发送一帧
     *  @param frame 待发送帧, 不得为 NULL
     *  @note 与 poll 从同一任务调用。
     *  @retval HAL_OK 帧已提交给硬件，完成数见诊断统计
     *  @retval HAL_ERR_BUSY 所有 TX 邮箱均被占用
     *  @retval HAL_ERR_CAN_BUS_OFF 正在恢复
     *  @retval HAL_ERR_PARAM / @ref HAL_ERR_NOT_READY */
    hal_status_t (*send)(hal_can_t *self, const hal_can_frame_t *frame);
    /** @brief 主循环调用: 出队接收帧并分发回调 */
    void (*poll)(hal_can_t *self);
    /** @brief 注册接收回调(多槽, 重复/槽满忽略) */
    void (*set_rx_callback)(hal_can_t *self, hal_can_rx_callback_t callback);
    /** @brief 读取诊断统计 */
    void (*get_diag)(hal_can_t *self, hal_can_diag_t *diag);
    /** @brief 读取关键寄存器实时快照(原始值, 供 'can reg' 位域分解; vtable 末尾追加) */
    void (*get_regs)(hal_can_t *self, hal_can_regs_t *regs);
    /** @brief 注册发送完成回调(vtable 末尾追加); 传 NULL 取消 */
    void (*set_tx_callback)(hal_can_t *self, hal_can_tx_callback_t callback);
} hal_can_ops_t;

/**
 * @brief CAN 对象
 * @details 首两成员顺序冻结（@ref hal_obj_t + ops 指针），后续字段只追加不改序。
 *          @warning 私有字段(initialized/started/tx_round/diag)禁止外部直接读写，
 *          统一通过 inline 包装或 get_diag 访问。
 */
struct hal_can {
    hal_obj_t            obj;          /**< 基类(name + instance)，首成员冻结 */
    const hal_can_ops_t *ops;          /**< 方法表 vtable，次成员冻结 */
    /* ── 私有状态 ─────────────────────────────────────────── */
    uint8_t              initialized;  /**< 硬件已初始化标志 */
    uint8_t              started;      /**< 控制器已启动标志 */
    uint8_t              tx_round;     /**< TX MB 轮换游标(N 缓冲, 发送时 % 邮箱数取模) */
    hal_can_diag_t       diag;         /**< 通道诊断统计 */
    const hal_can_mb_cfg_t *mb_cfg;    /**< MB/FIFO 配置(框架层从 cfg 注入, init 时读取) */
};

/** @brief CAN0 实例(FlexCAN0, 外部 CAN3 总线: 组合开关/诊断/NM) */
extern hal_can_t hal_can0;

/* CVM014x STOP handoff. Call only with IRQs masked and clocks available. */
hal_status_t hal_can0_pnet_arm(uint16_t std_id);
hal_status_t hal_can0_pnet_disarm(bool *matched);
/** @brief CAN1 实例(FlexCAN1, 外部 CAN1 总线: 车身/J1939) */
extern hal_can_t hal_can1;
/** @brief CAN2 实例(FlexCAN2, 预留) */
extern hal_can_t hal_can2;
/** @brief CAN3 实例(FlexCAN3, 预留) */
extern hal_can_t hal_can3;

/* ── inline 包装（应用层唯一入口，不直接摸 self->ops） ─────────── */

/** @brief 初始化硬件 @note 本函数仅转发 self->ops->init */
static inline hal_status_t hal_can_init(hal_can_t *self)
{
    return self->ops->init(self);
}

/** @brief 反初始化 @note 本函数仅转发 self->ops->deinit */
static inline hal_status_t hal_can_deinit(hal_can_t *self)
{
    return self->ops->deinit(self);
}

/** @brief 启动控制器 @note 本函数仅转发 self->ops->start */
static inline hal_status_t hal_can_start(hal_can_t *self)
{
    return self->ops->start(self);
}

/** @brief 停止控制器 @note 本函数仅转发 self->ops->stop */
static inline hal_status_t hal_can_stop(hal_can_t *self)
{
    return self->ops->stop(self);
}

/** @brief 非阻塞发送一帧 @note 本函数仅转发 self->ops->send */
static inline hal_status_t hal_can_send(hal_can_t *self,
                                        const hal_can_frame_t *frame)
{
    return self->ops->send(self, frame);
}

/** @brief 主循环分发接收帧 @note 本函数仅转发 self->ops->poll */
static inline void hal_can_poll(hal_can_t *self)
{
    self->ops->poll(self);
}

/** @brief 注册接收回调 @note 本函数仅转发 self->ops->set_rx_callback */
static inline void hal_can_set_rx_callback(hal_can_t *self,
                                           hal_can_rx_callback_t callback)
{
    self->ops->set_rx_callback(self, callback);
}

/** @brief 读取诊断统计 @note 本函数仅转发 self->ops->get_diag */
static inline void hal_can_get_diag(hal_can_t *self, hal_can_diag_t *diag)
{
    self->ops->get_diag(self, diag);
}

/** @brief 读取关键寄存器实时快照 @note 本函数仅转发 self->ops->get_regs */
static inline void hal_can_get_regs(hal_can_t *self, hal_can_regs_t *regs)
{
    self->ops->get_regs(self, regs);
}

/** @brief 注册发送完成回调 @note 本函数仅转发 self->ops->set_tx_callback */
static inline void hal_can_set_tx_callback(hal_can_t *self,
                                           hal_can_tx_callback_t callback)
{
    if (self->ops->set_tx_callback != NULL) {
        self->ops->set_tx_callback(self, callback);
    }
}

/** @brief 通道硬件是否已初始化(@ref hal_can_init 成功)
 *  @note  healthy-check 用途：应用层判断"该通道能否取样诊断统计"，避免
 *         在未 init 的实例上解引用 ops（@ref hal_can_get_diag 不做空指针防护） */
static inline bool hal_can_is_initialized(hal_can_t *self)
{
    return (self != NULL) && (self->initialized != 0U);
}

/** @brief 通道控制器是否处于启动(run)态(@ref hal_can_start 成功)
 *  @note  试运行健康判据之一：CAN 未启动 = 关键通信不可用，不应确认新 bank */
static inline bool hal_can_is_started(hal_can_t *self)
{
    return (self != NULL) && (self->started != 0U);
}

/* ── 通道批量 API（框架层 hal_can.c 实现, 上层按下标调用）──────────
 * 职责边界: 本组函数**只操作 MCU 侧 FlexCAN**(注入 cfg 的波特率/MB 配置 → init → start),
 * 不碰片外收发器。收发器模式(STB/EN)由 hal_can_trcv 子系统负责, 上电顺序与
 * 休眠唤醒仲裁属未来 CanSm/CanNm 的职责。
 * 应用层只调本组函数, 不直接引用 cfg 表(遵守单向依赖铁律)。 */
hal_status_t hal_can_start_all(void);
hal_status_t hal_can_stop_all(void);

/**
 * @brief  复位所有已初始化的 CAN 外设（寄存器回复位默认值，同时关中断）
 *
 * @details **移交场景专用**（boot → App 跳转前调用）：把 boot 阶段配置过的
 *          FlexCAN 外设整体软复位，使 App 侧 hal_canX_init() 从干净的复位态
 *          重新配置，避免 boot 残留（位时序 / 滤波器 / 中断使能 / 冻结态）影响 App。
 *
 *          依据：厂商 Bootloader 指南要求跳转序列为「设置栈、关中断、**部分模块
 *          恢复默认值**、跳转」；CVM 官方 demo 亦在跳转前对 CAN 做软复位。
 *          （设计 v3.0 修正项 R-3；览山 AN00003 / NXP AN12323 §2 同述。）
 *
 * @retval HAL_OK            全部成功
 * @retval HAL_ERR_HARDWARE  至少一个模块复位失败
 *
 * @note    仅复位「已初始化」的实例（cfg 表 enabled 且 init 过），未用通道不动。
 *          复位后实例回到未初始化态（@ref hal_can_is_initialized 为 false），
 *          调用方若需继续使用必须重新 @ref hal_can_init。
 * @warning 不复位片外收发器（属 hal_can_trcv 职责）；不复位引脚复用配置。
 */
hal_status_t hal_can_soft_reset_all(void);
hal_status_t hal_can_start_ch(uint8_t idx);
hal_status_t hal_can_stop_ch(uint8_t idx);
void         hal_can_poll_all(void);
hal_status_t hal_can_send_ch(uint8_t idx, const hal_can_frame_t *frame);
hal_can_t   *hal_can_get_ch(uint8_t idx);
const char  *hal_can_get_ch_name(uint8_t idx);
uint8_t      hal_can_get_ch_count(void);
const hal_can_mb_cfg_t *hal_can_get_ch_mb(uint8_t idx);

/** @} */ /* end of defgroup hal_can */

#ifdef __cplusplus
}
#endif

#endif /* HAL_CAN_H */
