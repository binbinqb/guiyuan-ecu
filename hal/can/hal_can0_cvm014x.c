/**
 * @file    hal_can0_cvm014x.c
 * @brief   CVM014x CAN0 适配层 — hal_can 接口实现(MB 邮箱模式)
 *
 * 硬件资源:
 *   - FlexCAN0: MB 邮箱模式(非 FIFO)
 *   - RX: 滤波表驱动(cfg_can 逐邮箱配置 ID/掩码/帧类型, 表第 i 项 = MB_i);
 *         ⚠ 2026-09-14 demo 对齐诊断: cfg 通道 0 表临时改为官方 flexcan_tx_rx_mb
 *         例程同款(34 项精确 ID + mask=0xFFFFFFFF + 4 TX), 邮箱布局随之变为
 *         RX MB0~33 / TX MB34~37 —— 业务滤波表待验证通过后恢复
 *   - TX: MB 紧随 RX 之后, N 缓冲轮换(1~4), 非阻塞发送
 *   - 中断: 6 组 ORed MB 中断全部使能(demo 同款); 单独使能 Bus-Off 中断
 *
 * 本文件是唯一 include CVM014x SDK 的地方(符合分层铁律)。
 * 遵守 MISRA C:2012 Required 规则。
 */

#include <string.h>

#include "hal_can.h"
#include "hal_clock.h"
#include "hal_irq.h"
#include "core_time.h"
#include "lwrb.h"
#include "drivers/flexcan/flexcan_drv.h"
#include "drivers/cpu/cva/CVM014x.h"

/* 硬件实例号 */
#define CAN_INSTANCE    (0U)
#define HAL_CAN_RX_POLL_BUDGET (8U)
/* 邮箱布局(运行时由 can_build_mb_cfg 按 cfg 滤波表计算)
 * 约定: RX 占 MB[0 .. rx_n-1], TX 紧随其后占 MB[rx_n .. rx_n+tx_n-1]。
 * TX 号必须跟随 rx_n 而非写死, 否则 cfg 减少 RX 表项时 TX 会落到 msgNum 之外。
 *
 * ⚠⚠ 九轮根因(2026-09-14 实锤, 八轮悬案解案) ⚠⚠
 * s_rx_is_ext 曾按旧版默认 8 滤波容量定义 [14]; round-1 把 cfg 通道 0 对齐
 * demo 例程扩到 34 项后, can_build_mb_cfg 的 RX 循环越界写 20 字节(标准帧
 * id_type=0, 全 0), 覆盖链接器紧邻排布的静态区 —— boot/IAR 布局下恰好清零
 * s_drv 四个寄存器基址指针。于是 FlexCanDrv_Configure->EnableCanCfgClk 经
 * 空 pccReg 读 flash(0x40/0x44 两字, 实测同为 0xB121, bit0=1)当作 LOCK_ST,
 * 写 key 到 0x40 无效 → 死等 L244, 表现为"CAN 时钟解锁死循环"假象。
 * 九轮 [can0-dbg] 取证(四指针全 0 + LOCK==LOCK_ST==B121)实锤。
 * demo 直调(const 表无运行期构建)与 app 旧 bin(8 滤波, 8≤14 不越界)均不
 * 触发, 故八轮 SDK 侧对照实验全部无效。
 * 铁律: 数组容量必须与 RX 上限联动 —— 改 cfg 滤波表项数, 先改这里。 */
#define HAL_CAN0_RX_MB_MAX   (34U)   /**< RX 邮箱上限(= cfg 通道 0 滤波表项数上限) */
#define HAL_CAN0_TX_MB_MAX   (4U)    /**< TX 邮箱上限(can_send N 缓冲轮换) */
#define CAN_FREEZE_WAIT_MAX  (10000U) /**< 进 Freeze 的等待循环上限(SDK 原为无界) */
#define CAN_MCR_MDIS         (1UL << 31) /**< MCR 模块禁用位 */
#define HAL_CAN0_MB_TOTAL    (HAL_CAN0_RX_MB_MAX + HAL_CAN0_TX_MB_MAX) /**< MB 总数 */
static uint8_t s_rx_mb_num = 8U;     /**< RX 邮箱总数(= 滤波表项数), 默认 8 */
static uint8_t s_rx_is_ext[HAL_CAN0_RX_MB_MAX]; /**< 每个 RX MB 的帧类型(1=扩展帧), ISR 标记 id_type 用 */
static uint8_t s_tx_mb_num = 2U;     /**< 发送邮箱数(1 或 2), 默认 2 双缓冲 */
static uint8_t s_tx_mb0    = 8U;     /**< 第 1 个发送邮箱号 = RX 总数 */
static uint8_t s_tx_mb1    = 9U;     /**< 第 2 个发送邮箱号 = tx_mb0+1 */
/* 默认 MB 配置(cfg 未注入时使用): 8 个标准帧 RX 全收 + 2 TX + 500k */
static const hal_can_mb_filter_t s_default_filter[8U] = {
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
    { .id = 0U, .mask = 0x00000000U, .id_type = HAL_CAN_ID_STD },
};
static const hal_can_mb_cfg_t s_default_mb = {
    .rx_filter     = s_default_filter,
    .rx_filter_num = 8U,
    .fifo_enable   = false,
    .tx_mb_num     = 2U,
    .baudrate      = 500000U,
};

/* ── 平台私有状态(依赖 SDK/middleware 类型, 不放 hal_can_t) ── */
static FlexCanDrvType s_drv;   /* CAN 驱动对象(绑定 CAN0 寄存器) */
static uint8_t s_rx_storage[(HAL_CAN_RX_QUEUE_LEN + 1U) * sizeof(hal_can_frame_t)];
static lwrb_t s_rx_rb;         /* 接收软件队列 */
static hal_can_rx_callback_t s_rx_cb[HAL_CAN_RX_CB_MAX];

/* MB 配置表(官方模式): FlexCanDrv_Configure 内部按此表逐 MB 调 CfgMsgObj,
 * 容量 = 上限 34 RX + 4 TX = 38(demo 对齐诊断配置的满额) */
static FlexCanDrv_MsgCfgType s_mb_cfg[HAL_CAN0_MB_TOTAL];
typedef enum {
    CAN_RECOVERY_IDLE = 0,
    CAN_RECOVERY_FREEZE,
    CAN_RECOVERY_WAIT_BUS,
} can_recovery_state_t;

static volatile can_recovery_state_t s_recovery;
static uint32_t s_tx_pending;
static uint16_t s_tx_handle[HAL_CAN0_TX_MB_MAX];  /* 各 TX 槽登记的句柄, 完成时回传 */
static hal_can_tx_callback_t s_tx_cb;             /* 发送完成回调(NULL=不通知) */

static void can_cancel_pending(hal_can_t *self, hal_status_t reason);

/**
 * @brief  抓取关键寄存器快照存入 diag(引擎死因判据)
 * @details 快照 6 个寄存器: MCR(引擎开关状态)/CTRL1(CLKSRC+位时序)/ECR(TEC/REC
 *          错误计数)/ESR1(FLTCONF 状态)/IFLAG1(MB 标志)。init 尾调用一次验证
 *          配置落位; Bus-Off 恢复前再次抓取现场。
 * @param[in] self CAN0 实例对象
 */
static void can_snap_regs(hal_can_t *self)
{
    FlexCanRegType *reg = s_drv.flexCanReg;

    self->diag.mcr_snap    = reg->MCR;
    self->diag.ctrl1_snap  = reg->CTRL1;
    self->diag.ecr_snap    = reg->ECR;
    self->diag.esr1_snap   = reg->ESR1;
    self->diag.iflag1_snap = reg->IFLAG1;
    self->diag.snap_valid  = 1U;
}

/**
 * @brief  按 cfg 滤波表构造 MB 配置表(供 FlexCanDrv_Configure 统一配置)
 * @details 官方模式(FlexCanDemo_Init): Configure 收到 msgCfg 数组后,
 *          内部逐 MB 调 CfgMsgObj —— **msgCfg 传 NULL 会崩**(Configure 内部
 *          for(j = msgCfg[i].msgBufId; ...) 不判空, NULL 读出垃圾
 *          msgBufId/msgBufLen 导致 MB 越界写/巨量循环, 表现为卡死)。
 *          滤波表第 i 项 = MB_i: msgId/isExtMsgId/individualMask 原样取自
 *          cfg 的 hal_can_mb_filter_t(适配层不做布局计算, 数据即配置);
 *          同时计算邮箱布局: s_rx_mb_num / s_rx_is_ext[] / s_tx_mb_num /
 *          s_tx_mb0 / s_tx_mb1, 供 ISR 遍历与 can_send 选邮箱使用。
 * @param[in]  self CAN 实例对象
 * @param[out] tbl  MB 配置表输出(调用方提供, 容量 >= 返回值)
 * @return MB 配置条目数(= rx_n + tx_n, 即 cfg.msgNum)
 * @pre    self->mb_cfg(或默认表)已通过 can_init 前置校验: rx_filter 非空且项数 >=1。
 * @note   rx_n 上限 34(留 4 给 TX); tx_n 被限制在 1~4: can_send 按
 *         tx_round 取模轮换 N 个 TX MB。
 * @note   mask 为 FlexCAN RXIMR 语义(bit=1 要求与 msgId 匹配, 0=全收);
 *         isExtMsgId 决定 FlexCAN 用 IDE 位匹配该帧是标准还是扩展 ——
 *         收扩展帧的表项 id_type 必须为 HAL_CAN_ID_EXT, 否则 IDE 不匹配被丢弃。
 */
static uint8_t can_build_mb_cfg(hal_can_t *self, FlexCanDrv_MsgCfgType *tbl)
{
    const hal_can_mb_cfg_t    *mb = (self->mb_cfg != NULL) ? self->mb_cfg : &s_default_mb;
    const hal_can_mb_filter_t *f;
    uint8_t rx_n;
    uint8_t tx_n;
    uint8_t i;
    FlexCanDrv_MsgCfgType *p;

    /* RX 滤波表: cfg 配好的逐邮箱条目, 上限=HAL_CAN0_RX_MB_MAX(数组容量联动, 见
     * 文件头九轮根因注释; 超出部分静默截断 —— 收不到的帧在 cfg 侧应显式可见) */
    f    = mb->rx_filter;
    rx_n = (mb->rx_filter_num > HAL_CAN0_RX_MB_MAX) ? HAL_CAN0_RX_MB_MAX
                                                    : mb->rx_filter_num;
    tx_n = (mb->tx_mb_num == 0U) ? 1U : ((mb->tx_mb_num > HAL_CAN0_TX_MB_MAX) ? HAL_CAN0_TX_MB_MAX
                                                                              : mb->tx_mb_num);

    s_rx_mb_num = rx_n;
    s_tx_mb_num = tx_n;
    s_tx_mb0    = rx_n;
    s_tx_mb1    = (uint8_t)(rx_n + ((tx_n > 1U) ? 1U : 0U));

    /* RX 邮箱段: 滤波表第 i 项原样落入 MB_i(id_type 决定 IDE 匹配) */
    for (i = 0U; i < rx_n; i++) {
        s_rx_is_ext[i] = (f[i].id_type == HAL_CAN_ID_EXT) ? 1U : 0U;
        p = &tbl[i];
        (void)memset(p, 0, sizeof(*p));
        p->msgBufId       = i;
        p->msgBufLen      = 1U;     /* 单邮箱: 深度 1 */
        p->msgId          = f[i].id;
        p->isExtMsgId     = (s_rx_is_ext[i] != 0U) ? true : false;
        p->intEnable      = true;   /* RX 需中断, ISR 收帧入软件队列 */
        p->msgType        = FLEXCANDRV_MSGTYPE_RX;
        p->dlc            = DLC_BYTE_8;
        p->individualMask = f[i].mask;
    }

    /* TX 邮箱: 紧随所有 RX 之后, 帧 ID 运行时填; 不开中断走轮询 */
    for (i = 0U; i < tx_n; i++) {
        p = &tbl[rx_n + i];
        (void)memset(p, 0, sizeof(*p));
        p->msgBufId       = (uint8_t)(rx_n + i);
        p->msgBufLen      = 1U;     /* 单邮箱: 深度 1 */
        p->intEnable      = false;  /* TX 走 GetMsgObjFlag 轮询, ISR 不处理 TX MB */
        p->msgType        = FLEXCANDRV_MSGTYPE_TX;
        p->dlc            = DLC_BYTE_8;
        p->individualMask = 0U;
    }

    return (uint8_t)(rx_n + tx_n);
}

/**
 * @brief 将接收帧写入软件队列
 * @details 队列满时丢弃新帧，读指针只由任务上下文推进。
 * @param self  CAN0 实例对象
 * @param frame 待入队的接收帧
 */
static void can_rx_store(hal_can_t *self, const hal_can_frame_t *frame)
{
    if (lwrb_write_ex(&s_rx_rb, frame, (lwrb_sz_t)sizeof(*frame),
                      NULL, LWRB_FLAG_WRITE_ALL) != 0U) {
        self->diag.rx_count++;
    } else {
        self->diag.rx_drop_count++;
    }
}

/* 注: 本文件曾有 can_enable_clock()(Configure 前显式解锁 PCC + 开 CFG/OP 门),
 * 2026-09-14 boot/IAR 实测定案删除: 门控写后 PCC 自动回锁, 且回锁后的
 * key 写(含紧随的补写)恒不生效, SDK FlexCanDrv_Configure->EnableCanCfgClk
 * 的解锁循环死等 LOCK_ST 清零, 卡死在 flexcan_drv.c L244。
 * 回归 demo 金标准路径(flexcan_tx_rx_mb, 本板 IAR 实证跑通完整收发):
 * 不做任何提前开门 —— SDK 首次 key 解锁有效, CFG 门由 EnableCanCfgClk 开,
 * OP 门由 SoftReset 内 EnableCanOperationClk 开, LPMACK 等待实证可通过。 */

/**
 * @brief 查询 CAN 工作时钟 = APB 总线时钟
 * @details FlexCAN 无独立外设时钟(clock_drv.c 无 Can 条目), 工作时钟即 clk_apb,
 *          由 SystemInit 定为 60M, 此处只读查询(hal_clock_get_freq)。
 * @return APB 频率(Hz); 查询失败返回 0
 */
static uint32_t can_bus_clock(void)
{
    uint32_t freq = 0U;

    if (hal_clock_get_freq(HAL_CLOCK_APB, &freq) != HAL_OK) {
        return 0U;
    }
    return freq;
}

/**
 * @brief  初始化 CAN0 控制器(经典 CAN, 500k, MB 邮箱模式)
 * @param[in] self CAN0 实例对象
 * @return @ref hal_status_t
 * @retval HAL_OK 成功(重复调用幂等返回)
 * @note   只初始化不启动, 中断在 start() 时才使能;
 *         重置运行时状态时不清 obj/ops 冻结成员。
 */
static hal_status_t can_init(hal_can_t *self)
{
    FlexCanDrv_InitHwParType hw_par;
    /* ⚠ 十三轮A实锤(2026-09-15): SDK GetDefaultCfg 仅填 22/45 字段, 漏填 listenMode/
     * selected3bitSampling/warningIntEnable/pnMode 族 —— 裸栈变量=垃圾直入寄存器:
     * LPB=1 回环曾致"发送完成(回环自收)但 CANTX 无输出"(Kvaser 收不到),
     * 且垃圾相位随代码布局漂移(十轮 LPB=0 → 十二轮 LPB=1)。
     * memset 零化兜底全部漏填字段(={0} 会触发 Pe188 枚举警告);
     * demo 幸存仅因其 cfg 是 static(.bss 清零)。 */
    FlexCanDrv_ControllerCfgType cfg;
    (void)memset(&cfg, 0, sizeof(cfg));
    uint32_t bus_clk;

    if (self->initialized != 0U) {
        return HAL_OK;   /* 幂等 */
    }


    /* 前置校验: 宁可让 bring-up 早失败, 也不留"cfg 填了但不生效"的假配置。
     * 1) FIFO 接收路径本适配层尚未实现, cfg 若置 true 直接报不支持;
     * 2) RX 滤波表必须配好(逐邮箱 ID/掩码/帧类型), 空表无从收帧。 */
    {
        const hal_can_mb_cfg_t *mb_chk = (self->mb_cfg != NULL) ? self->mb_cfg : &s_default_mb;
        if (mb_chk->fifo_enable) {
            return HAL_ERR_NOT_SUPPORTED;
        }
        if ((mb_chk->rx_filter == NULL) || (mb_chk->rx_filter_num == 0U)) {
            return HAL_ERR_PARAM;
        }
    }

    /* 重置运行时状态(注意: 不清 obj/ops 冻结成员) */
    self->started  = 0U;
    self->tx_round = 0U;
    s_tx_pending = 0U;
    (void)memset(s_tx_handle, 0, sizeof(s_tx_handle));
    s_recovery = CAN_RECOVERY_IDLE;
    (void)memset(&self->diag, 0, sizeof(self->diag));
    (void)memset(s_rx_cb, 0, sizeof(s_rx_cb));
    (void)lwrb_init(&s_rx_rb, s_rx_storage, sizeof(s_rx_storage));

    /* 初始化驱动对象(寄存器绑定) */
    hw_par.canInstanceIdx = CAN_INSTANCE;
    hw_par.canRamNum      = 3U;   /* 官方 mcu.c: CAN0=3/CAN1=2/CAN2=1(共享消息RAM划分) */
    FlexCanDrv_Init(&s_drv, CAN0, PCC, SCG, SIM, &hw_par);
    /* can_enable_clock 已删(2026-09-14 实测): 提前解锁开门致 SDK 二次解锁死循环,
     * 回归 demo 路径 —— PCC 解锁与 CFG/OP 门开启全部交给 SDK(详见上方说明块) */

    /* 经典 CAN 使用 8 字节邮箱，仅启用 Bus-Off 错误中断。 */
    FlexCanDrv_GetDefaultCfg(&cfg);
    cfg.clkSrc               = FLEXCANDRV_CLKSRC_CHICLK;
    cfg.fdEnable             = false;
    cfg.fdISOEnable          = false;
    cfg.enhancefifoEnable    = false;
    cfg.msgBufDataLenSel     = FLEXCANDRV_MB_SIZE_BYTE_8;
    cfg.individualMaskEnable = true;
    cfg.busoffIntEnable       = true;
    /* 官方模式(FlexCanDemo_Init): 先构造 msgCfg 表再 Configure。
     * Configure 内部 for(j = msgCfg[i].msgBufId; ...) 直接解引用 msgCfg,
     * 传 NULL 会读到垃圾 msgBufId/msgBufLen -> MB 越界写 -> 卡死在 Configure。 */
    cfg.msgCfg = s_mb_cfg;
    cfg.msgNum = can_build_mb_cfg(self, s_mb_cfg);
    {
        const hal_can_mb_cfg_t *mb = (self->mb_cfg != NULL) ? self->mb_cfg : &s_default_mb;
        bus_clk = can_bus_clock();
        FlexCanDrv_BitTimingCalc(&cfg.bitTiming, bus_clk, mb->baudrate,
                                 7500U, 2500U, 0U);
    }
    (void)FlexCanDrv_Configure(&s_drv, &cfg);

    /* 手册定案(2026-09-11 表 45-31/45.5.1.1): CTRL1(含 CLKSRC bit13)不被 SOFTRST
     * 复位 —— 旧版"CLKSRC 被 SoftReset 回滚"根因假设作废; 且 CLKSRC 在 Freeze
     * 模式下只读, 旧版 freeze 往返补写既无效又有卡停引擎风险, 已删除。
     * Configure 内部的 SetClockSource 正常生效, 此处只需快照验证配置落位。 */
    can_snap_regs(self);

    /* Configure 返回 void，只能按落位后的 MDIS 判断模块是否真的使能；
     * 仍为 1 说明时钟门或解锁未成功，配置没有生效。 */
    if ((self->diag.mcr_snap & CAN_MCR_MDIS) != 0U) {
        return HAL_ERR_HARDWARE;
    }

    self->initialized = 1U;
    return HAL_OK;
}

/** @brief 反初始化 CAN0: 关中断, 回到未初始化态(未初始化时幂等返回) */
static hal_status_t can_deinit(hal_can_t *self)
{
    if (self->initialized == 0U) {
        return HAL_OK;
    }
    hal_irq_disable((uint16_t)CAN0_ORed_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_0_15_MB_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_16_31_MB_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_32_47_MB_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_48_63_MB_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_64_79_MB_IRQn);
    hal_irq_disable((uint16_t)CAN0_ORed_80_95_MB_IRQn);
    /* 收尾在途事务：反初始化同样不能让调用方等一个不会到来的确认。 */
    can_cancel_pending(self, HAL_ERR_NOT_READY);
    self->initialized = 0U;
    self->started     = 0U;
    return HAL_OK;
}

/**
 * @brief  启动 CAN0: 控制器进正常模式 + 使能 6 组邮箱中断(demo 对齐)
 * @param[in] self CAN0 实例对象
 * @return @ref hal_status_t
 * @retval HAL_ERR_NOT_INIT 尚未初始化
 */
static hal_status_t can_start(hal_can_t *self)
{
    /* 6 组 ORed MB 中断(demo 对齐: FlexCanDemo_Init 全部使能) */
    static const uint16_t s_mb_irqs[6U] = {
        (uint16_t)CAN0_ORed_0_15_MB_IRQn,  (uint16_t)CAN0_ORed_16_31_MB_IRQn,
        (uint16_t)CAN0_ORed_32_47_MB_IRQn, (uint16_t)CAN0_ORed_48_63_MB_IRQn,
        (uint16_t)CAN0_ORed_64_79_MB_IRQn, (uint16_t)CAN0_ORed_80_95_MB_IRQn,
    };
    uint8_t i;

    if (self->initialized == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    if (self->started != 0U) {
        return HAL_OK;
    }
    if (s_recovery == CAN_RECOVERY_IDLE) {
        FlexCanDrv_Start(&s_drv);
    }
    hal_irq_clear_pending((uint16_t)CAN0_ORed_IRQn);
    hal_irq_enable((uint16_t)CAN0_ORed_IRQn);
    for (i = 0U; i < 6U; i++) {
        hal_irq_clear_pending(s_mb_irqs[i]);
        hal_irq_enable(s_mb_irqs[i]);
    }
    self->started = 1U;
    return HAL_OK;
}

/** @brief 停止 CAN0: 关中断, 保持已初始化态(可再次 start) */
static hal_status_t can_stop(hal_can_t *self)
{
    /* 6 组 ORed MB 中断与 start() 对应, stop 时全部关闭 */
    static const uint16_t s_mb_irqs[6U] = {
        (uint16_t)CAN0_ORed_0_15_MB_IRQn,  (uint16_t)CAN0_ORed_16_31_MB_IRQn,
        (uint16_t)CAN0_ORed_32_47_MB_IRQn, (uint16_t)CAN0_ORed_48_63_MB_IRQn,
        (uint16_t)CAN0_ORed_64_79_MB_IRQn, (uint16_t)CAN0_ORed_80_95_MB_IRQn,
    };
    FlexCanRegType *reg = s_drv.flexCanReg;
    uint8_t i;
    uint32_t wait;

    if (self->initialized == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    hal_irq_disable((uint16_t)CAN0_ORed_IRQn);
    for (i = 0U; i < 6U; i++) {
        hal_irq_disable(s_mb_irqs[i]);
    }

    /* 真正停止通信：进 Freeze + HALT，硬件不再参与总线仲裁与应答。
     * 保留 MB 与时序配置，再次 start() 时 SDK 的 Start 会清掉这两位。
     * SDK 的等待是无界的，这里加计数上限，避免总线异常时卡死。 */
    FlexCanReg_SetFreezeMode(reg, true);
    FlexCanReg_SetHaltMode(reg, true);
    /* FRZACK=1 表示已进入 Freeze（见 flexcan_reg.h 的返回值说明）。
     * 等的是"尚未进入"，SDK 原实现无界，这里加计数上限防总线异常卡死。 */
    for (wait = 0U; (wait < CAN_FREEZE_WAIT_MAX) &&
                    (FlexCanReg_GetFreezeAck(reg) == 0U); wait++) {
    }

    /* 无论是否真的冻结都要收尾在途事务：每个被受理的请求必须有且仅有一次确认，
     * 否则 CanSM / ISO-TP 会一直等一个永远不会来的回调。 */
    can_cancel_pending(self, HAL_ERR_NOT_READY);

    self->started = 0U;

    /* 没进 Freeze 就不能宣称已停止：CanSM 与 Power Manager 依赖这个返回值
     * 判断控制器是否真的离线。 */
    if (FlexCanReg_GetFreezeAck(reg) == 0U) {
        return HAL_ERR_TIMEOUT;
    }
    return HAL_OK;
}

/* 发送与轮询由同一个任务调用，TX 邮箱不启用中断。 */
static void can_complete_tx(hal_can_t *self)
{
    uint16_t done[HAL_CAN0_TX_MB_MAX];
    uint8_t  count = 0U;
    uint8_t  slot;

    for (slot = 0U; slot < s_tx_mb_num; slot++) {
        uint32_t bit = 1UL << slot;
        uint8_t mb = (uint8_t)(s_tx_mb0 + slot);

        if (((s_tx_pending & bit) != 0U) &&
            (FlexCanDrv_GetMsgObjFlag(&s_drv, mb) != 0U)) {
            FlexCanDrv_ClearMsgObjFlag(&s_drv, mb);
            s_tx_pending &= ~bit;
            self->diag.tx_done_count++;
            done[count] = s_tx_handle[slot];
            count++;
        }
    }

    /* 回调放到扫描之后统一触发：回调里可能立刻发下一帧，重入扫描会重复取同一槽。 */
    for (slot = 0U; slot < count; slot++) {
        if (s_tx_cb != NULL) {
            s_tx_cb(self->obj.instance, done[slot], HAL_OK);
        }
    }
}

/**
 * @brief 取消所有未完成的发送请求, 逐个通知调用方
 * @param self   对象
 * @param reason 通知结果码(bus-off / 控制器停止)
 * @details 保证"每个受理的请求有且仅有一次确认": 被取消的请求同样回调,
 *          否则上层只能靠超时兜底, 连续帧节拍会失控。
 */
static void can_cancel_pending(hal_can_t *self, hal_status_t reason)
{
    uint16_t cancelled[HAL_CAN0_TX_MB_MAX];
    uint8_t  count = 0U;
    uint8_t  slot;

    for (slot = 0U; slot < s_tx_mb_num; slot++) {
        if ((s_tx_pending & (1UL << slot)) != 0U) {
            cancelled[count] = s_tx_handle[slot];
            count++;
            self->diag.tx_cancel_count++;
        }
    }
    s_tx_pending = 0U;

    for (slot = 0U; slot < count; slot++) {
        if (s_tx_cb != NULL) {
            s_tx_cb(self->obj.instance, cancelled[slot], reason);
        }
    }
}

static hal_status_t can_send(hal_can_t *self, const hal_can_frame_t *frame)
{
    FlexCanDrv_MsgObjType msg_obj;
    FlexCanDrv_MsgCfgType mb_cfg;
    uint8_t slot;
    uint8_t offset;
    uint8_t mb;

    if ((frame == NULL) || (frame->dlc > HAL_CAN_MAX_DLC) ||
        ((frame->id_type != HAL_CAN_ID_STD) && (frame->id_type != HAL_CAN_ID_EXT)) ||
        (frame->id > ((frame->id_type == HAL_CAN_ID_STD) ? HAL_CAN_ID_MAX_STD : HAL_CAN_ID_MAX_EXT))) {
        return HAL_ERR_PARAM;
    }
    if (self->started == 0U) {
        return HAL_ERR_NOT_READY;
    }
    if (s_recovery != CAN_RECOVERY_IDLE) {
        return HAL_ERR_CAN_BUS_OFF;
    }

    can_complete_tx(self);
    for (offset = 0U; offset < s_tx_mb_num; offset++) {
        slot = (uint8_t)((self->tx_round + offset) % s_tx_mb_num);
        if ((s_tx_pending & (1UL << slot)) == 0U) {
            break;
        }
    }
    if (offset == s_tx_mb_num) {
        self->diag.tx_busy_count++;
        return HAL_ERR_BUSY;
    }

    mb = (uint8_t)(s_tx_mb0 + slot);
    /* SetTxMsg 只复制数据，ID、IDE 和 DLC 由 CfgMsgObj 写入。 */
    (void)memset(&mb_cfg, 0, sizeof(mb_cfg));
    mb_cfg.msgBufId   = mb;
    mb_cfg.msgId      = frame->id;
    mb_cfg.isExtMsgId = (frame->id_type == HAL_CAN_ID_EXT);
    mb_cfg.msgType    = FLEXCANDRV_MSGTYPE_TX;
    mb_cfg.dlc        = frame->dlc;
    FlexCanDrv_CfgMsgObj(&s_drv, &mb_cfg, mb);

    (void)memset(&msg_obj, 0, sizeof(msg_obj));
    msg_obj.msgBufId = mb;
    msg_obj.dlc      = frame->dlc;
    (void)memcpy(msg_obj.data, frame->data, frame->dlc);

    FlexCanDrv_SetTxMsg(&s_drv, &msg_obj);
    hal_irq_critical_enter();
    if (s_recovery != CAN_RECOVERY_IDLE) {
        hal_irq_critical_exit();
        return HAL_ERR_CAN_BUS_OFF;
    }
    s_tx_pending |= 1UL << slot;
    s_tx_handle[slot] = frame->tx_handle;
    FlexCanDrv_TransmitMsg(&s_drv, &msg_obj);
    self->tx_round = (uint8_t)((slot + 1U) % s_tx_mb_num);
    self->diag.tx_count++;
    self->diag.last_error = HAL_OK;
    hal_irq_critical_exit();
    return HAL_OK;
}

static void can_recover_busoff(hal_can_t *self)
{
    FlexCanRegType *reg = s_drv.flexCanReg;
    FlexCanDrv_ErrStatusType err;
    uint8_t slot;

    if (s_recovery == CAN_RECOVERY_FREEZE) {
        if ((FlexCanReg_GetFreezeAck(reg) == 0U) ||
            (FlexCanReg_GetNotReadyFlag(reg) == 0U)) {
            return;
        }

        /* 冻结后回收已完成的邮箱，写 INACTIVE 取消其余旧请求。 */
        can_complete_tx(self);
        for (slot = 0U; slot < s_tx_mb_num; slot++) {
            if ((s_tx_pending & (1UL << slot)) != 0U) {
                uint8_t mb = (uint8_t)(s_tx_mb0 + slot);

                FlexCanDrv_CfgMsgObj(&s_drv, &s_mb_cfg[mb], mb);
                FlexCanDrv_ClearMsgObjFlag(&s_drv, mb);
            }
        }
        /* 邮箱复位后逐个通知。直接清 s_tx_pending 会让上层永远等不到终态，
         * ISO-TP 尤其致命：它可能卡在某一帧的发送确认上。 */
        can_cancel_pending(self, HAL_ERR_HARDWARE);
        s_recovery = CAN_RECOVERY_WAIT_BUS;
        /* SDK 的 Start 会原地等待。恢复由后续 poll 检查。 */
        FlexCanReg_SetFreezeMode(reg, false);
        FlexCanReg_SetHaltMode(reg, false);
    } else if ((FlexCanReg_GetFreezeAck(reg) == 0U) &&
               (FlexCanReg_GetNotReadyFlag(reg) == 0U)) {
        FlexCanDrv_GetErrorStatusFlag(&s_drv, &err);
        if (err.fltConfSts != FLEXCANDRV_FLTCONFSTS_BUSOFF) {
            s_recovery = CAN_RECOVERY_IDLE;
        }
    }
}

/** @brief 在任务上下文回收发送邮箱并限量分发接收帧 */
static void can_poll(hal_can_t *self)
{
    hal_can_frame_t frame;
    uint8_t remaining;
    uint8_t i;

    if (self->started == 0U) {
        return;
    }
    if (s_recovery == CAN_RECOVERY_IDLE) {
        can_complete_tx(self);
    } else {
        can_recover_busoff(self);
    }
    for (remaining = HAL_CAN_RX_POLL_BUDGET; remaining != 0U; remaining--) {
        if (lwrb_read(&s_rx_rb, &frame, (lwrb_sz_t)sizeof(frame)) != (lwrb_sz_t)sizeof(frame)) {
            break;
        }
        for (i = 0U; i < HAL_CAN_RX_CB_MAX; i++) {
            if (s_rx_cb[i] != NULL) {
                s_rx_cb[i](self->obj.instance, &frame);
            }
        }
    }
}

/**
 * @brief 注册接收回调(最多 HAL_CAN_RX_CB_MAX 个, 重复注册忽略, 槽满忽略)
 * @param[in] self     CAN0 实例对象
 * @param[in] callback 回调函数; 传 NULL 无操作
 */
static void can_set_rx_callback(hal_can_t *self, hal_can_rx_callback_t callback)
{
    uint8_t i;

    HAL_UNUSED(self);
    if (callback == NULL) {
        return;
    }
    for (i = 0U; i < HAL_CAN_RX_CB_MAX; i++) {
        if (s_rx_cb[i] == callback) {
            return;   /* 重复注册: 忽略 */
        }
        if (s_rx_cb[i] == NULL) {
            s_rx_cb[i] = callback;
            return;
        }
    }
    /* 槽满: 忽略 */
}

/** @brief 导出诊断计数快照(收发/丢帧/错误/last_error) */
static void can_get_diag(hal_can_t *self, hal_can_diag_t *diag)
{
    if (diag != NULL) {
        /* 临界区保护: 防 ISR 并发更新计数时快照撕裂 */
        hal_irq_critical_enter();
        *diag = self->diag;
        hal_irq_critical_exit();
    }
}

/**
 * @brief 读取关键寄存器实时快照(原始值, 'can reg' 命令负责位域分解)
 * @param[in]  self CAN0 实例对象
 * @param[out] regs 寄存器快照输出(传 NULL 无操作)
 */
static void can_get_regs(hal_can_t *self, hal_can_regs_t *regs)
{
    FlexCanRegType *reg = s_drv.flexCanReg;

    HAL_UNUSED(self);
    if (regs != NULL) {
        regs->mcr      = reg->MCR;
        regs->ctrl1    = reg->CTRL1;
        regs->cbt      = reg->CBT;
        regs->ecr      = reg->ECR;
        regs->esr1     = reg->ESR1;
        regs->iflag1   = reg->IFLAG1;
        /* MB32~63 完成标志在第二标志寄存器(reg1): TX MB34~37 的完成标志只能在这里看到,
         * IFLAG1 恒 0 不代表 TX 没完成 —— 十三轮判读 IFLAG1=0 是误判陷阱 */
        regs->iflag2   = FlexCanReg_GetMsgBufInterruptFlagReg(reg, 1U);
        regs->imask1   = reg->IMASK1;
        regs->rxmgmask = reg->RXMGMASK;
        /* TX 邮箱原始 CS/ID(8B 模式每 MB 16 字节 = 4 个 32 位字: CS/ID/DATA_LO/DATA_HI)。
         * 判读: CODE=0xC(TX_REQUEST)驻留 = 引擎未取走请求(不发);
         *       CODE=0x8(TX_INACTIVE)+IFLAG1 无标志 = 请求消失但未完成(被吞);
         *       CODE=0x8+IFLAG1 置位 = 正常完成。 */
        {
            volatile const uint32_t *mb = (volatile const uint32_t *)(uint32_t)FlexCanReg_GetMsgBufferStartAddr(reg);

            regs->tx_mbno[0] = s_tx_mb0;
            regs->tx_mbno[1] = s_tx_mb1;
            regs->tx_cs[0]   = mb[(uint32_t)s_tx_mb0 * 4U];
            regs->tx_id[0]   = mb[(uint32_t)s_tx_mb0 * 4U + 1U];
            regs->tx_cs[1]   = mb[(uint32_t)s_tx_mb1 * 4U];
            regs->tx_id[1]   = mb[(uint32_t)s_tx_mb1 * 4U + 1U];
        }
    }
}

/**
 * @brief CAN0 邮箱中断公共处理: 遍历全部 RX MB 收帧入软件队列
 * @details 每个 RX MB 的帧类型在 init 时由滤波表写入 s_rx_is_ext[](表项 id_type 声明),
 *          ISR 按该表标记 id_type, 不靠 ID 数值猜(更可靠)。
 *          6 组 ORed MB 中断(0_15/16_31/32_47/48_63/64_79/80_95)共用本函数
 *          (demo 对齐: 6 组中断全部使能)—— 各组 handler 都完整遍历 RX MB,
 *          标志未置位时 GetMsgObjFlag 直接跳过, 重复遍历无害。
 *          TX MB(34~37) intEnable=false 不进 IMASK, 其完成标志由 can_send
 *          轮询消费, 不会在中断里触发。
 * @note   ISR 纪律: 只清标志/搬数据/计数, 业务处理交给主循环 poll。
 */
static void can_rx_isr_collect(void)
{
    uint8_t i;
    uint8_t rx_total = s_rx_mb_num;

    for (i = 0U; i < rx_total; i++) {
        if (FlexCanDrv_GetMsgObjFlag(&s_drv, i) != 0U) {
            FlexCanDrv_MsgObjType msg_obj;

            (void)memset(&msg_obj, 0, sizeof(msg_obj));
            msg_obj.msgBufId = i;
            FlexCanDrv_GetRxMsg(&s_drv, &msg_obj);
            FlexCanDrv_ClearMsgObjFlag(&s_drv, i);

            {
                hal_can_frame_t frame;
                frame.id = msg_obj.msgId;
                frame.id_type = (s_rx_is_ext[i] != 0U) ? HAL_CAN_ID_EXT : HAL_CAN_ID_STD;
                frame.dlc = (msg_obj.dlc > HAL_CAN_MAX_DLC)
                          ? HAL_CAN_MAX_DLC : msg_obj.dlc;
                (void)memcpy(frame.data, msg_obj.data, frame.dlc);
                frame.tx_handle     = 0U;
                /* 权威时间取 Core Time 快照。等 Timer 自由运行计数落地后，
                 * 这里应改读原始计数，避免用周期更新的毫秒快照充当精确事件时刻。 */
                frame.timestamp_ms  = time_now_ms();
                can_rx_store(&hal_can0, &frame);
            }
        }
    }
}

/* 6 组 ORed MB 中断入口(向量表名与启动文件一致, demo 同款全开) */
void CAN0_ORed_0_15_MB_Handler(void)
{
    can_rx_isr_collect();
}

void CAN0_ORed_16_31_MB_Handler(void)
{
    can_rx_isr_collect();
}

void CAN0_ORed_32_47_MB_Handler(void)
{
    can_rx_isr_collect();
}

void CAN0_ORed_48_63_MB_Handler(void)
{
    can_rx_isr_collect();
}

void CAN0_ORed_64_79_MB_Handler(void)
{
    can_rx_isr_collect();
}

void CAN0_ORed_80_95_MB_Handler(void)
{
    can_rx_isr_collect();
}

/** @brief CAN0 Bus-Off 中断，向量名与 SDK 启动文件一致 */
void CAN0_ORed_Handler(void)
{
    FlexCanDrv_ErrStatusType err;
    uint32_t err_status = 0U;

    FlexCanDrv_GetErrorStatusFlag(&s_drv, &err);
    if (err.busOffInt == 0U) {
        return;
    }

    hal_can0.diag.error_count++;
    hal_can0.diag.busoff_count++;
    can_snap_regs(&hal_can0);
    s_recovery = CAN_RECOVERY_FREEZE;
    /* SDK 的 Stop/Abort 会等待硬件，ISR 只发起冻结请求。 */
    FlexCanReg_SetFreezeMode(s_drv.flexCanReg, true);
    FlexCanReg_SetHaltMode(s_drv.flexCanReg, true);
    FlexCanDrv_ClearErrStatusFlag(&s_drv, FLEXCANDRV_ESR_STATUS_BOFFINT_MASK);

    /* 汇总错误标志为位图(有错误位置 1) */
    if (err.bit1Err != 0U)   { err_status |= 0x0001U; }
    if (err.bit0Err != 0U)   { err_status |= 0x0002U; }
    if (err.ackErr  != 0U)   { err_status |= 0x0004U; }
    if (err.crcErr  != 0U)   { err_status |= 0x0008U; }
    if (err.formErr != 0U)   { err_status |= 0x0010U; }
    if (err.stuffErr != 0U)  { err_status |= 0x0020U; }
    if (err.errOvr  != 0U)   { err_status |= 0x0040U; }
    hal_can0.diag.last_error_status = err_status;
    hal_can0.diag.last_error_event   = 1U;
    hal_can0.diag.last_error         = HAL_ERR_CAN_BUS_OFF;
}

/* ================================================================
 * CAN0 方法表与实例
 * ================================================================ */
static void can_set_tx_callback(hal_can_t *self, hal_can_tx_callback_t callback)
{
    HAL_UNUSED(self);
    s_tx_cb = callback;
}

static const hal_can_ops_t hal_can0_ops = {
    .init            = can_init,
    .deinit          = can_deinit,
    .start           = can_start,
    .stop            = can_stop,
    .send            = can_send,
    .poll            = can_poll,
    .set_rx_callback = can_set_rx_callback,
    .get_diag        = can_get_diag,
    .get_regs        = can_get_regs,
    .set_tx_callback = can_set_tx_callback,
};

hal_can_t hal_can0 = {
    .obj         = { .name = "CAN0_BODY", .instance = CAN_INSTANCE },
    .ops         = &hal_can0_ops,
    .initialized = 0U,
    .started     = 0U,
    .tx_round    = 0U,
    .diag        = { .last_error = HAL_OK },
};

/* CVM014x RM §45.5.6, §45.8.31–36. SDK has no PN filter/flag API. */
#define CAN_PN_WUMF             (1UL << 16U)
#define CAN_PN_WTOF             (1UL << 17U)
#define CAN_PN_MATCH_ONCE       (1UL << 8U)
#define CAN_PN_STD_ID_SHIFT     18U
#define CAN_PN_STD_ID_MASK      0x7FFU
#define CAN_PN_IDE_RTR_MASK     (3UL << 29U)

static bool can_pnet_freeze(FlexCanRegType *reg, bool freeze)
{
    uint32_t wait = CAN_FREEZE_WAIT_MAX;

    FlexCanReg_SetFreezeMode(reg, freeze);
    FlexCanReg_SetHaltMode(reg, freeze);
    while (wait-- != 0U) {
        if ((FlexCanReg_GetFreezeAck(reg) != 0U) == freeze) {
            return true;
        }
    }
    return false;
}

hal_status_t hal_can0_pnet_arm(uint16_t std_id)
{
    FlexCanRegType *reg = s_drv.flexCanReg;

    if ((hal_can0.started == 0U) || (hal_can0.initialized == 0U)) {
        return HAL_ERR_NOT_READY;
    }
    if (std_id > CAN_PN_STD_ID_MASK) {
        return HAL_ERR_PARAM;
    }
    if ((s_recovery != CAN_RECOVERY_IDLE) || (FlexCanReg_GetBusoffIntFlag(reg) != 0U)) {
        return HAL_ERR_CAN_BUS_OFF;
    }
    if (s_tx_pending != 0U) {
        return HAL_ERR_BUSY;
    }
    if (!can_pnet_freeze(reg, true)) {
        (void)can_pnet_freeze(reg, false);
        return HAL_ERR_TIMEOUT;
    }
    FlexCanReg_SetMcrPneten(reg, 1U);
    reg->FLT_ID1 = (uint32_t)std_id << CAN_PN_STD_ID_SHIFT;
    reg->FLT_ID2_IDMASK = (CAN_PN_STD_ID_MASK << CAN_PN_STD_ID_SHIFT) | CAN_PN_IDE_RTR_MASK;
    reg->WU_MTC = CAN_PN_WUMF | CAN_PN_WTOF;
    reg->CTRL1_PN = CAN_PN_WUMF | CAN_PN_MATCH_ONCE;
    hal_irq_clear_pending(CAN0_FrameWakeup_IRQn);
    hal_irq_enable(CAN0_FrameWakeup_IRQn);
    if (!can_pnet_freeze(reg, false)) {
        bool ignored;

        (void)hal_can0_pnet_disarm(&ignored);
        return HAL_ERR_TIMEOUT;
    }
    return HAL_OK;
}

hal_status_t hal_can0_pnet_disarm(bool *matched)
{
    FlexCanRegType *reg = s_drv.flexCanReg;
    uint32_t wait = CAN_FREEZE_WAIT_MAX;

    *matched = false;
    hal_irq_disable(CAN0_FrameWakeup_IRQn);
    while ((FlexCanReg_GetLowPowerAck(reg) != 0U) && (wait > 0U)) {
        wait--;
    }
    if (wait == 0U) {
        return HAL_ERR_TIMEOUT;
    }
    *matched = (reg->WU_MTC & CAN_PN_WUMF) != 0U;
    reg->CTRL1_PN &= ~CAN_PN_WUMF;
    reg->WU_MTC = CAN_PN_WUMF | CAN_PN_WTOF;
    hal_irq_clear_pending(CAN0_FrameWakeup_IRQn);
    if (!can_pnet_freeze(reg, true)) {
        (void)can_pnet_freeze(reg, false);
        return HAL_ERR_TIMEOUT;
    }
    FlexCanReg_SetMcrPneten(reg, 0U);
    return can_pnet_freeze(reg, false) ? HAL_OK : HAL_ERR_TIMEOUT;
}
