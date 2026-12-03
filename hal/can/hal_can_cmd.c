/**
 * @file    hal_can_cmd.c
 * @brief   CAN Shell 调试命令(CVM014x) — 仅 MCU 侧 FlexCAN
 *
 * 用法:
 *   can list                            列通道: 名/实例/started/波特率/MB/收发计数
 *   can send <ch> <id> <dlc> <d0..dn>   发一帧(id/data 十六进制, 兼容 0x 前缀;
 *                                       id 自动判 11/29 位)
 *   can recv [ch] [n]                   从后台缓冲取最近 n 帧打印(默认 10, 纯文本)
 *   can mode <ch> <start|stop>          启停通道(仅 MCU 控制器, 不动收发器)
 *   can diag <ch>                       详细诊断(收发/丢帧/错误/last_error)
 *   can reg <ch>                        关键寄存器实时值 + 位域分解 + 超时快照
 *                                       (定位"引擎为什么不发帧"的核心手段)
 *
 * @section HAL_CAN_CMD_SCOPE 职责边界
 * 本命令**只操作 MCU 侧 FlexCAN**。片外收发器(TJA1040/1043)的模式/唤醒/故障
 * 由独立命令 `trcv` 负责(见 hal_can_trcv_cmd.c)。
 * 若 `can send` 显示 OK 但对端收不到, 先用 `trcv list` 确认收发器是否在 NORMAL。
 *
 * 设计要点:
 *   - **纯文本输出, 不用 cJSON**(工程 Heap_Size=0x100=256B, cJSON 直接 malloc 必失败;
 *     且上位机解析纯文本/hex 同样稳妥)。
 *   - **后台持续缓冲**: 经 hal_can_cmd_attach() 注册的 sniffer 回调, 把到达的帧
 *     持续落入模块内 ring 缓冲; `can recv` 从中取出打印, 取走即消费(丢旧保新)。
 *     这样不必"命令执行瞬间去等帧"——那个时刻大概率无帧。
 *   - **不 include cfg_can.h**: 通过 hal_can_get_ch* 访问器取通道信息, 保持
 *     cmd 层与 cfg 表解耦。
 *
 * 示例输出:
 *   > can recv 1
 *   [ch=1 id=0x18FEF100 ext dlc=8] 01 02 03 04 05 06 07 08
 *   [ch=1 id=0x123 std dlc=3] AA BB CC
 */

#include "hal_can.h"
#include "hal_can_cmd.h"
#include "hal_sh.h"
#include <string.h>
#include <stdint.h>

/* ── 后台帧捕获 ring（供 recv 打印, 丢旧保新）────────────────── */
#define CAN_CMD_RXBUF_LEN   64U     /**< 缓冲帧数(64×~19B ≈ 1.2KB) */

/** @brief ring 缓冲条目(含来源通道号, 因 hal_can_frame_t 不带 ch) */
typedef struct {
    uint8_t          ch;     /**< 来源通道(bus->obj.instance) */
    hal_can_frame_t  frame;  /**< 帧数据 */
} can_cmd_rxbuf_entry_t;

static can_cmd_rxbuf_entry_t s_rxbuf[CAN_CMD_RXBUF_LEN];
static uint8_t s_rxbuf_head  = 0U;  /**< 下一写位置 */
static uint8_t s_rxbuf_tail  = 0U;  /**< 下一读位置 */
static uint8_t s_rxbuf_count = 0U;  /**< 当前条目数 */
static uint8_t s_attached    = 0U;  /**< sniffer 是否已注册(幂等) */
static volatile uint16_t s_last_tx_handle; /**< 最近一次确认带回的句柄 */
static volatile hal_status_t s_last_tx_result; /**< 最近一次确认的结果码 */
static uint16_t s_tx_seq;                  /**< 发送序号, 写入 tx_handle 供确认链路验证 */

/**
 * @brief 发送完成回调
 * @param controller 通道号
 * @param tx_handle  发送时登记的句柄
 * @details 仅记录最后一个句柄，供 can diag 观察确认通路是否接通。
 */
static void can_cmd_tx_cb(uint8_t controller, uint16_t tx_handle,
                          hal_status_t result);

/**
 * @brief ring 推入一帧(满则覆盖最旧)
 * @param ch    来源通道
 * @param frame 帧指针(不得为 NULL)
 */
static void can_cmd_rxbuf_push(uint8_t ch, const hal_can_frame_t *frame)
{
    s_rxbuf[s_rxbuf_head].ch    = ch;
    s_rxbuf[s_rxbuf_head].frame = *frame;
    s_rxbuf_head = (uint8_t)((s_rxbuf_head + 1U) % CAN_CMD_RXBUF_LEN);
    if (s_rxbuf_count < CAN_CMD_RXBUF_LEN) {
        s_rxbuf_count++;
    } else {
        /* 满: 头已覆盖最旧, 尾前移跳过被覆盖项 */
        s_rxbuf_tail = (uint8_t)((s_rxbuf_tail + 1U) % CAN_CMD_RXBUF_LEN);
    }
}

/**
 * @brief sniffer 回调(注册为各通道 RX 消费者之一)
 * @param controller 通道号(bus->obj.instance)
 * @param frame      帧(栈上临时)
 */
static void can_cmd_sniff_cb(uint8_t controller, const hal_can_frame_t *frame)
{
    if (frame != NULL) {
        can_cmd_rxbuf_push(controller, frame);
    }
}

static void can_cmd_tx_cb(uint8_t controller, uint16_t tx_handle,
                          hal_status_t result)
{
    HAL_UNUSED(controller);
    s_last_tx_handle = tx_handle;
    s_last_tx_result = result;
}

/**
 * @brief 注册 sniffer 回调到所有通道(仅一次)
 * @retval HAL_OK 成功
 * @note   应在 hal_can_start_all() 之后、主循环之前调用。
 */
hal_status_t hal_can_cmd_attach(void)
{
    uint8_t i;
    uint8_t n = hal_can_get_ch_count();

    if (s_attached != 0U) {
        return HAL_OK;   /* 幂等 */
    }
    for (i = 0U; i < n; i++) {
        hal_can_t *bus = hal_can_get_ch(i);
        if (bus != NULL) {
            hal_can_set_rx_callback(bus, can_cmd_sniff_cb);
            hal_can_set_tx_callback(bus, can_cmd_tx_cb);
        }
    }
    s_attached = 1U;
    return HAL_OK;
}

/* ── 参数解析（手写, 避免 strtoul 触发半主机 __rt_raise → _sys_exit）── */
/**
 * @brief 解析无符号整数(支持 0x/0X 前缀; 无前缀时按调用者指定的默认进制)
 * @param s 待解析字符串
 * @param default_base 无 0x 前缀时使用的进制(10=十进制, 16=十六进制)
 * @return 解析值; 非数字/空串/溢出返回 -1
 */
static int32_t parse_num(const char *s, int default_base)
{
    int32_t v = 0;
    int     base = default_base;
    int     digits = 0;

    if (s == NULL) {
        return -1;
    }
    if ((s[0] == '0') && ((s[1] == 'x') || (s[1] == 'X'))) {
        base = 16;
        s += 2;
    }
    if (*s == '\0') {
        return -1;
    }
    while (*s != '\0') {
        int d;
        if ((*s >= '0') && (*s <= '9')) {
            d = (int)(*s - '0');
        } else if ((base == 16) && (*s >= 'a') && (*s <= 'f')) {
            d = (int)(*s - 'a' + 10);
        } else if ((base == 16) && (*s >= 'A') && (*s <= 'F')) {
            d = (int)(*s - 'A' + 10);
        } else {
            return -1;
        }
        /* 溢出保护: v*base+d 不超 int32 正范围 */
        if (v > ((0x7FFFFFFFL - (int32_t)d) / (int32_t)base)) {
            return -1;
        }
        v = v * (int32_t)base + (int32_t)d;
        digits++;
        s++;
    }
    return (digits == 0) ? -1 : v;
}

/**
 * @brief 校验通道下标并返回 bus
 * @param arg 通道下标字符串
 * @param idx 输出: 解析后的下标
 * @return bus 指针; 非法返回 NULL(已打印错误)
 */
static hal_can_t *can_cmd_pick_ch(const char *arg, uint8_t *idx)
{
    int32_t    v = parse_num(arg, 10);
    hal_can_t *bus;

    if ((v < 0) || (v >= (int32_t)hal_can_get_ch_count())) {
        hal_sh_print("can: ch out of range (0~%u)\r\n",
                     (unsigned int)(hal_can_get_ch_count() - 1U));
        return NULL;
    }
    bus = hal_can_get_ch((uint8_t)v);
    if (bus == NULL) {
        hal_sh_print("can: ch%d has no bus\r\n", (int)v);
        return NULL;
    }
    *idx = (uint8_t)v;
    return bus;
}

/**
 * @brief 打印一帧(纯文本一行)
 * @param ch    来源通道(显示用)
 * @param frame 帧
 */
static void can_cmd_print_frame(uint8_t ch, const hal_can_frame_t *frame)
{
    uint8_t i;

    hal_sh_print("[ch=%u id=0x%X %s dlc=%u t=%u]",
                 (unsigned int)ch,
                 (unsigned int)frame->id,
                 (frame->id_type == HAL_CAN_ID_EXT) ? "ext" : "std",
                 (unsigned int)frame->dlc,
                 (unsigned int)frame->timestamp_ms);
    for (i = 0U; i < frame->dlc; i++) {
        hal_sh_print(" %02X", (unsigned int)frame->data[i]);
    }
    hal_sh_print("\r\n");
}

/** @brief can list — 列所有通道状态(波特率/RX 滤波表来自 cfg_can) */
static void can_cmd_list(void)
{
    uint8_t i;
    uint8_t n = hal_can_get_ch_count();

    hal_sh_print("can channels (%u):\r\n", (unsigned int)n);
    for (i = 0U; i < n; i++) {
        hal_can_t              *bus = hal_can_get_ch(i);
        const hal_can_mb_cfg_t *mb  = hal_can_get_ch_mb(i);
        hal_can_diag_t          diag;

        if (bus == NULL) {
            hal_sh_print("[%u] %-10s (no bus)\r\n",
                         (unsigned int)i, hal_can_get_ch_name(i));
            continue;
        }
        hal_can_get_diag(bus, &diag);
        hal_sh_print("[%u] %-10s CAN%u run=%u baud=%u rxmb=%u txmb=%u fifo=%u "
                     "rx=%u tx=%u drop=%u\r\n",
                     (unsigned int)i,
                     hal_can_get_ch_name(i),
                     (unsigned int)bus->obj.instance,
                     (unsigned int)bus->started,
                     (mb != NULL) ? (unsigned int)mb->baudrate      : 0U,
                     (mb != NULL) ? (unsigned int)mb->rx_filter_num : 0U,
                     (mb != NULL) ? (unsigned int)mb->tx_mb_num     : 0U,
                     (mb != NULL) ? (unsigned int)(mb->fifo_enable ? 1U : 0U) : 0U,
                     (unsigned int)diag.rx_count,
                     (unsigned int)diag.tx_count,
                     (unsigned int)diag.rx_drop_count);
    }
    hal_sh_print("(trcv mode: use 'trcv list')\r\n");
}

/**
 * @brief can recv [ch] [n] — 从后台缓冲取帧打印
 * @param argc 参数个数
 * @param argv 参数数组(argv[2]=通道可选, argv[3]=条数可选)
 */
static void can_cmd_recv(int argc, char *argv[])
{
    int32_t  ch = -1;
    int32_t  n  = 10;
    uint8_t  printed = 0U;

    if (argc >= 3) {
        ch = parse_num(argv[2], 10);
        if ((ch < 0) || (ch >= (int32_t)hal_can_get_ch_count())) {
            hal_sh_print("can: ch out of range\r\n");
            return;
        }
    }
    if (argc >= 4) {
        n = parse_num(argv[3], 10);
        if (n <= 0) {
            n = 10;
        }
    }

    /* 取走即消费: 弹栈到指定通道匹配且达 n 条为止 */
    while (s_rxbuf_count > 0U) {
        can_cmd_rxbuf_entry_t e = s_rxbuf[s_rxbuf_tail];
        s_rxbuf_tail = (uint8_t)((s_rxbuf_tail + 1U) % CAN_CMD_RXBUF_LEN);
        s_rxbuf_count--;
        if ((ch >= 0) && ((uint8_t)ch != e.ch)) {
            continue;   /* 不匹配的通道: 消费掉(调试可接受) */
        }
        can_cmd_print_frame(e.ch, &e.frame);
        printed++;
        if ((int32_t)printed >= n) {
            break;
        }
    }
    if (printed == 0U) {
        hal_sh_print("can: no frames\r\n");
    }
}

/**
 * @brief can send <ch> <id> <dlc> <d0..dn> — 发一帧
 * @param argc 参数个数
 * @param argv 参数数组
 * @note   id 与数据字节按**十六进制**解析(兼容 0x 前缀), 与 CAN 调试工具惯例一致;
 *         通道号与 dlc 为十进制。
 */
static void can_cmd_send(int argc, char *argv[])
{
    uint8_t         idx;
    int32_t         id, dlc;
    uint8_t         i;
    hal_can_frame_t f;
    hal_status_t status;

    if (argc < 5) {
        hal_sh_print("can send <ch> <id> <dlc> <d0..dn>  (id/data: hex)\r\n");
        return;
    }
    if (can_cmd_pick_ch(argv[2], &idx) == NULL) {
        return;
    }
    id  = parse_num(argv[3], 16);
    dlc = parse_num(argv[4], 10);

    if (id < 0) {
        hal_sh_print("can: bad id\r\n");
        return;
    }
    if ((dlc < 0) || (dlc > (int32_t)HAL_CAN_MAX_DLC)) {
        hal_sh_print("can: dlc 0~8\r\n");
        return;
    }
    if ((int32_t)(argc - 5) < dlc) {
        hal_sh_print("can: data count < dlc\r\n");
        return;
    }

    (void)memset(&f, 0, sizeof(f));
    f.id      = (uint32_t)id;
    f.id_type = (id > (int32_t)HAL_CAN_ID_MAX_STD) ? HAL_CAN_ID_EXT : HAL_CAN_ID_STD;
    f.dlc     = (uint8_t)dlc;
    for (i = 0U; i < (uint8_t)dlc; i++) {
        int32_t b = parse_num(argv[5U + i], 16);
        if ((b < 0) || (b > 255)) {
            hal_sh_print("can: byte[%u] bad\r\n", (unsigned int)i);
            return;
        }
        f.data[i] = (uint8_t)b;
    }

    f.tx_handle = ++s_tx_seq;   /* 自动序号, 完成回调原样带回 */
    status = hal_can_send_ch(idx, &f);
    if (status == HAL_OK) {
        hal_sh_print("can: send ch=%u id=0x%X %s dlc=%u QUEUED\r\n",
                     (unsigned int)idx, (unsigned int)f.id,
                     (f.id_type == HAL_CAN_ID_EXT) ? "ext" : "std",
                     (unsigned int)f.dlc);
    } else if (status == HAL_ERR_BUSY) {
        hal_sh_print("can: send BUSY\r\n");
    } else if (status == HAL_ERR_CAN_BUS_OFF) {
        hal_sh_print("can: send BUS OFF\r\n");
    } else {
        hal_sh_print("can: send FAIL (%d)\r\n", (int)status);
    }
}

/**
 * @brief can mode <ch> <start|stop> — 启停 MCU 控制器
 * @param argc 参数个数
 * @param argv 参数数组
 * @note 只动 MCU FlexCAN; 收发器模式请用 `trcv mode`。
 */
static void can_cmd_mode(int argc, char *argv[])
{
    uint8_t idx;

    if (argc < 4) {
        hal_sh_print("can mode <ch> <start|stop>\r\n");
        return;
    }
    if (can_cmd_pick_ch(argv[2], &idx) == NULL) {
        return;
    }
    if (strcmp(argv[3], "start") == 0) {
        hal_sh_print("can: ch=%u start %s\r\n", (unsigned int)idx,
                     (hal_can_start_ch(idx) == HAL_OK) ? "OK" : "FAIL");
    } else if (strcmp(argv[3], "stop") == 0) {
        hal_sh_print("can: ch=%u stop %s\r\n", (unsigned int)idx,
                     (hal_can_stop_ch(idx) == HAL_OK) ? "OK" : "FAIL");
    } else {
        hal_sh_print("can: start|stop\r\n");
    }
}

/**
 * @brief can diag <ch> — 详细诊断
 * @param argc 参数个数
 * @param argv 参数数组
 */
static void can_cmd_diag(int argc, char *argv[])
{
    uint8_t        idx;
    hal_can_t     *bus;
    hal_can_diag_t d;

    if (argc < 3) {
        hal_sh_print("can diag <ch>\r\n");
        return;
    }
    bus = can_cmd_pick_ch(argv[2], &idx);
    if (bus == NULL) {
        return;
    }
    hal_can_get_diag(bus, &d);
    hal_sh_print("can diag[%u] %s:\r\n", (unsigned int)idx, hal_can_get_ch_name(idx));
    hal_sh_print("  init=%u run=%u\r\n",
                 (unsigned int)bus->initialized, (unsigned int)bus->started);
    hal_sh_print("  rx=%u tx=%u tx_done=%u drop=%u tx_busy=%u err=%u busoff=%u\r\n",
                 (unsigned int)d.rx_count, (unsigned int)d.tx_count,
                 (unsigned int)d.tx_done_count,
                 (unsigned int)d.rx_drop_count, (unsigned int)d.tx_busy_count,
                 (unsigned int)d.error_count, (unsigned int)d.busoff_count);
    hal_sh_print("  last_err=%d err_event=%u err_status=0x%X tx_cancel=%u\r\n",
                 (int)d.last_error, (unsigned int)d.last_error_event,
                 (unsigned int)d.last_error_status, (unsigned int)d.tx_cancel_count);
    hal_sh_print("  tx_pending=%u recovery_timeout=%u rx_hw_overrun=%u\r\n",
                 (unsigned int)d.tx_pending, (unsigned int)d.recovery_timeout_count,
                 (unsigned int)d.rx_hw_overrun_count);
    hal_sh_print("  last_tx_handle=%u result=%d\r\n",
                 (unsigned int)s_last_tx_handle, (int)s_last_tx_result);
    if (d.snap_valid != 0U) {
        hal_sh_print("  snap: MCR=0x%08X CTRL1=0x%08X ECR=0x%08X ESR1=0x%08X IFLAG1=0x%08X\r\n",
                     (unsigned int)d.mcr_snap, (unsigned int)d.ctrl1_snap,
                     (unsigned int)d.ecr_snap, (unsigned int)d.esr1_snap,
                     (unsigned int)d.iflag1_snap);
    } else {
        hal_sh_print("  snap: none (init 未完成)\r\n");
    }
}

/**
 * @brief can reg <ch> — 关键寄存器实时值 + 位域分解 + Bus-Off 快照
 * @param argc 参数个数
 * @param argv 参数数组
 * @details 位域与 CVM014x flexcan_reg.h 一致(注意与标准 NXP FlexCAN 不同:
 *          FRZACK=bit24/SOFTRST=bit25, CLKSRC 在 CTRL1 bit13)。
 *          健康读数(正常运行): MDIS=0 HALT=0 NOTRDY=0 FRZACK=0 LPMACK=0
 *          CLKSRC=1 FLTCONF=0(ERRACTIVE) TEC/REC≈0。
 */
static void can_cmd_reg(int argc, char *argv[])
{
    uint8_t        idx;
    hal_can_t     *bus;
    hal_can_regs_t r;
    hal_can_diag_t d;
    const char    *flt_name;

    if (argc < 3) {
        hal_sh_print("can reg <ch>\r\n");
        return;
    }
    bus = can_cmd_pick_ch(argv[2], &idx);
    if (bus == NULL) {
        return;
    }
    hal_can_get_regs(bus, &r);
    hal_can_get_diag(bus, &d);

    /* FLTCONF 语义(错误计数器状态): 0=主动错误 1=被动错误 2=总线关闭 */
    switch ((r.esr1 >> 4) & 3U) {
        case 0U:  flt_name = "ERR_ACTIVE"; break;
        case 1U:  flt_name = "ERR_PASSIVE"; break;
        case 2U:  /* fall through */
        default:  flt_name = "BUS_OFF"; break;
    }

    hal_sh_print("can reg[%u] %s (FlexCAN%u):\r\n",
                 (unsigned int)idx, hal_can_get_ch_name(idx),
                 (unsigned int)bus->obj.instance);
    hal_sh_print(" MCR   =0x%08X  MDIS=%u FRZ=%u HALT=%u NOTRDY=%u FRZACK=%u LPMACK=%u FDEN=%u MAXMB=%u\r\n",
                 (unsigned int)r.mcr,
                 (unsigned int)((r.mcr >> 31U) & 1U),
                 (unsigned int)((r.mcr >> 30U) & 1U),
                 (unsigned int)((r.mcr >> 28U) & 1U),
                 (unsigned int)((r.mcr >> 27U) & 1U),
                 (unsigned int)((r.mcr >> 24U) & 1U),
                 (unsigned int)((r.mcr >> 20U) & 1U),
                 (unsigned int)((r.mcr >> 11U) & 1U),
                 (unsigned int)(r.mcr & 0x7FU));
    hal_sh_print(" CTRL1 =0x%08X  CLKSRC=%u ERRMSK=%u BOFFMSK=%u  (经典 CAN 位时序现役于 CBT: BTF=1 时 CTRL1 时序字段无效)\r\n",
                 (unsigned int)r.ctrl1,
                 (unsigned int)((r.ctrl1 >> 13U) & 1U),
                 (unsigned int)((r.ctrl1 >> 14U) & 1U),
                 (unsigned int)((r.ctrl1 >> 15U) & 1U));
    hal_sh_print(" ECR   =0x%08X  TEC=%u REC=%u\r\n",
                 (unsigned int)r.ecr,
                 (unsigned int)(r.ecr & 0xFFU),
                 (unsigned int)((r.ecr >> 8U) & 0xFFU));
    hal_sh_print(" ESR1  =0x%08X  SYNCH=%u IDLE=%u TX=%u RX=%u FLTCONF=%u(%s) BOFFINT=%u ERRINT=%u "
                 "BIT1ERR=%u BIT0ERR=%u ACKERR=%u CRCERR=%u FRMERR=%u STFERR=%u TXWRN=%u RXWRN=%u\r\n",
                 (unsigned int)r.esr1,
                 (unsigned int)((r.esr1 >> 18U) & 1U),
                 (unsigned int)((r.esr1 >> 7U) & 1U),
                 (unsigned int)((r.esr1 >> 6U) & 1U),
                 (unsigned int)((r.esr1 >> 3U) & 1U),
                 (unsigned int)((r.esr1 >> 4U) & 3U), flt_name,
                 (unsigned int)((r.esr1 >> 2U) & 1U),
                 (unsigned int)((r.esr1 >> 1U) & 1U),
                 (unsigned int)((r.esr1 >> 15U) & 1U),
                 (unsigned int)((r.esr1 >> 14U) & 1U),
                 (unsigned int)((r.esr1 >> 13U) & 1U),
                 (unsigned int)((r.esr1 >> 12U) & 1U),
                 (unsigned int)((r.esr1 >> 11U) & 1U),
                 (unsigned int)((r.esr1 >> 10U) & 1U),
                 (unsigned int)((r.esr1 >> 9U) & 1U),
                 (unsigned int)((r.esr1 >> 8U) & 1U));
    {
        /* CBT 位域(手册 45.8.19): BTF(31)/EPRESDIV(30:21)/ERJW(20:16)/
         * EPROPSEG(15:10)/EPSEG1(9:5)/EPSEG2(4:0); BTF=1 时 CBT 位时序生效 */
        uint32_t epresdiv = (r.cbt >> 21U) & 0x3FFU;
        uint32_t erjw     = (r.cbt >> 16U) & 0x1FU;
        uint32_t epropseg = (r.cbt >> 10U) & 0x3FU;
        uint32_t epseg1   = (r.cbt >> 5U) & 0x1FU;
        uint32_t epseg2   = r.cbt & 0x1FU;
        uint32_t num_tq   = 1U + (epropseg + 1U) + (epseg1 + 1U) + (epseg2 + 1U);
        uint32_t samp_ppt = ((1U + (epropseg + 1U) + (epseg1 + 1U)) * 100U) / num_tq;

        hal_sh_print(" CBT   =0x%08X  BTF=%u EPRESDIV=%u ERJW=%u EPROPSEG=%u EPSEG1=%u EPSEG2=%u"
                     "  (位时序: %uTq, 采样点 %u%%, 波特率=PEclk/(%u*%u))\r\n",
                     (unsigned int)r.cbt,
                     (unsigned int)((r.cbt >> 31U) & 1U),
                     (unsigned int)epresdiv, (unsigned int)erjw,
                     (unsigned int)epropseg, (unsigned int)epseg1, (unsigned int)epseg2,
                     (unsigned int)num_tq, (unsigned int)samp_ppt,
                     (unsigned int)(epresdiv + 1U), (unsigned int)num_tq);
    }
    hal_sh_print(" IFLAG1=0x%08X  IFLAG2=0x%08X (MB32~63 完成标志, TXMB34~37 在此)\r\n"
                 " IMASK1=0x%08X  RXMGMASK=0x%08X\r\n",
                 (unsigned int)r.iflag1, (unsigned int)r.iflag2,
                 (unsigned int)r.imask1,
                 (unsigned int)r.rxmgmask);
    /* TX 邮箱现场(MB34~37 的完成标志在 IFLAG2): CODE=0xC(TX_REQUEST)驻留=引擎未取走请求
     * 或发送未完成; CODE=0x8(TX_INACTIVE)+IFLAG2 无标志=请求消失但未见完成(被吞/被中止);
     * CODE=0x8+IFLAG2 置位=帧已上总线(can_send 成功路径会清标志, 平时读数多为 0x8+无标志) */
    {
        static const char *const code_name[16] = {
            "INACTIVE", "?1", "?2", "?3", "RX_READY", "?5", "?6", "?7",
            "TX_INACTIVE", "ABORT", "?A", "?B", "TX_REQUEST", "?D", "?E", "?F"
        };
        uint8_t k;

        for (k = 0U; k < 2U; k++) {
            uint32_t cs = r.tx_cs[k];

            hal_sh_print(" TXMB%u CS=0x%08X (CODE=%X %s DLC=%u IDE=%u RTR=%u) ID=0x%08X\r\n",
                         (unsigned int)r.tx_mbno[k], (unsigned int)cs,
                         (unsigned int)((cs >> 24U) & 0xFU),
                         code_name[(cs >> 24U) & 0xFU],
                         (unsigned int)((cs >> 16U) & 0xFU),
                         (unsigned int)((cs >> 21U) & 1U),
                         (unsigned int)((cs >> 20U) & 1U),
                         (unsigned int)r.tx_id[k]);
        }
    }

    /* 快照段: init 尾抓一次(验证配置落位), Bus-Off 时再抓(覆盖为失败现场) */
    if (d.snap_valid != 0U) {
        hal_sh_print(" snap   (init/bus-off):\r\n");
        hal_sh_print("   MCR   =0x%08X  CTRL1=0x%08X  CLKSRC=%u\r\n",
                     (unsigned int)d.mcr_snap, (unsigned int)d.ctrl1_snap,
                     (unsigned int)((d.ctrl1_snap >> 13U) & 1U));
        hal_sh_print("   ECR   =0x%08X (TEC=%u REC=%u)  ESR1=0x%08X (FLTCONF=%u)  IFLAG1=0x%08X\r\n",
                     (unsigned int)d.ecr_snap,
                     (unsigned int)(d.ecr_snap & 0xFFU),
                     (unsigned int)((d.ecr_snap >> 8U) & 0xFFU),
                     (unsigned int)d.esr1_snap,
                     (unsigned int)((d.esr1_snap >> 4U) & 3U),
                     (unsigned int)d.iflag1_snap);
    } else {
        hal_sh_print(" snap: none (init 未完成)\r\n");
    }
}

/**
 * @brief can 主命令分发
 * @param argc 参数个数(含命令名)
 * @param argv 参数数组
 * @return 恒 0
 */
static int cmd_can(int argc, char *argv[])
{
    if (argc < 2) {
        hal_sh_print("can list | send <ch> <id> <dlc> <d0..> | recv [ch] [n] | "
                     "mode <ch> <start|stop> | diag <ch> | reg <ch>  (send id/data: hex)\r\n");
        return 0;
    }
    if (strcmp(argv[1], "list") == 0) {
        can_cmd_list();
    } else if (strcmp(argv[1], "recv") == 0) {
        can_cmd_recv(argc, argv);
    } else if (strcmp(argv[1], "send") == 0) {
        can_cmd_send(argc, argv);
    } else if (strcmp(argv[1], "mode") == 0) {
        can_cmd_mode(argc, argv);
    } else if (strcmp(argv[1], "diag") == 0) {
        can_cmd_diag(argc, argv);
    } else if (strcmp(argv[1], "reg") == 0) {
        can_cmd_reg(argc, argv);
    } else {
        hal_sh_print("can: unknown '%s'\r\n", argv[1]);
    }
    return 0;
}

HAL_SH_EXPORT_CMD(can, cmd_can, "can -- list|send|recv|mode|diag|reg (MCU FlexCAN)");
