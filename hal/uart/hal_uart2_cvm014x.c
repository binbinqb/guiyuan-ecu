/**
 * @file    hal_uart2_cvm014x.c
 * @brief   CVM014x UART2 实例实现 — 仅管 UART2, 不依赖其他实例
 *
 * @details 设计:
 *   - 本文件自含 UART2 的上下文/中断/收发, 方法用 static(文件内私有)
 *   - 回调在任务上下文由 poll() 触发, ISR 只读硬件入环 + 置标志
 *   - 发送带超时, 接收错误/溢出计数
 *   - 环形缓冲满时在临界区内"丢最旧"(避免 SPSC 竞争)
 *
 * @note    平台相关状态(UartDrvType/lwrb/回调)全部放本文件 static;
 *          平台无关状态(initialized/diag)进对象 @ref hal_uart_t, 对齐 can/i2c/spi。
 * @warning init 只清私有状态与 static 上下文, 不清 obj/ops 冻结成员。
 *
 * 遵守 MISRA C:2012 Required 规则。
 *
 * @ingroup hal_uart
 */

#include "hal_uart.h"
#include "hal_clock.h"
#include "hal_irq.h"
#include "lwrb.h"
#include "drivers/uart/uart_drv.h"
#include "drivers/cpu/cva/CVM014x.h"

#define UART_RX_RING_SIZE   (256U)      /**< 接收环形缓冲大小(字节) */
#define UART_TX_TIMEOUT     (1000000U)  /**< 发送超时计数(循环计数) */

/* ── 平台相关状态(SDK/middleware 依赖, 不进对象) ──────────────── */
static UartDrvType               s_drv;                    /**< SDK 驱动句柄 */
static uint8_t                   s_rx_buf[UART_RX_RING_SIZE + 1U]; /**< lwrb 需多 1 字节 */
static lwrb_t                    s_rx_ring;                /**< 接收环形缓冲 */
static volatile uint8_t          s_rx_pending;             /**< ISR 置位, poll 清零 */
static hal_uart_rx_callback_t    s_rx_cb;                  /**< 接收回调 */

/* 波特率白名单校验 */
static bool baud_is_valid(hal_uart_baud_t baud)
{
    switch (baud) {
    case HAL_UART_BAUD_300:
    case HAL_UART_BAUD_1200:
    case HAL_UART_BAUD_2400:
    case HAL_UART_BAUD_4800:
    case HAL_UART_BAUD_9600:
    case HAL_UART_BAUD_115200:
    case HAL_UART_BAUD_230400:
    case HAL_UART_BAUD_460800:
    case HAL_UART_BAUD_921600:
        return true;
    default:
        return false;
    }
}

/* 单字节入环, 满则丢最旧(丢旧保新)并计数
 * 在临界区内完成"丢最旧+写新", 避免与 poll/read 的读指针竞争 */
static void ring_push(uint8_t data)
{
    hal_irq_critical_enter();

    if (lwrb_get_free(&s_rx_ring) == 0U) {
        (void)lwrb_skip(&s_rx_ring, 1U);
        hal_uart2.diag.rx_ovf_count++;
    }
    if (lwrb_write(&s_rx_ring, &data, 1U) == 0U) {
        hal_uart2.diag.rx_ovf_count++;   /* 写入未成功, 独立计数 */
    }
    s_rx_pending = 1U;

    hal_irq_critical_exit();
}

/* ── UART2 中断服务: 只读硬件入环, 不调用户回调 ── */
void UART2_RxTx_Handler(void)
{
    uint16_t raw;

    if (hal_uart2.initialized == 0U) {
        return;   /* 未初始化, 忽略可能的中断 */
    }

    while (UartDrv_GetStatus(&s_drv, UARTDRV_STATUS_RDRF)) {
        raw = UartDrv_RxData(&s_drv);
        if (raw != UARTDRV_READ_DATA_INVALID) {
            ring_push((uint8_t)(raw & 0xFFU));
        } else {
            hal_uart2.diag.rx_err_count++;
        }
    }
}

/* 使能并查询 UART2 时钟频率
 * 时钟源/分频由 cfg_clock.c 表决定(源=PLL_DIV2=60M), 此处只做使能+回读 */
static uint32_t bus_clock(void)
{
    uint32_t freq = 0U;

    if (hal_clock_enable(HAL_CLOCK_UART2, &freq) != HAL_OK) {
        return 0U;
    }
    return freq;
}

static hal_status_t uart_init(hal_uart_t *self, const hal_uart_cfg_t *cfg)
{
    UartDrv_InitCfgType uartInitCfg;
    uint32_t freq;

    if (self->initialized != 0U) {
        return HAL_ERR_ALREADY_INIT;   /* 已初始化, 不重复配置 */
    }
    if (cfg == NULL) {
        return HAL_ERR_PARAM;
    }
    /* 校验暂未实现的配置, 不静默忽略 */
    if (cfg->rx_mode != HAL_UART_RX_MODE_INTERRUPT) {
        return HAL_ERR_PARAM;
    }
    if (cfg->flow != HAL_UART_FLOW_NONE) {
        return HAL_ERR_NOT_SUPPORTED;   /* RTS/CTS 预留 */
    }
    if (!baud_is_valid(cfg->baud)) {
        return HAL_ERR_PARAM;   /* 非法波特率 */
    }

    /* 只清私有状态与静态上下文, 不清 obj/ops 冻结成员 */
    self->initialized         = 0U;
    self->diag.rx_err_count   = 0U;
    self->diag.rx_ovf_count   = 0U;
    self->diag.last_error     = HAL_OK;
    s_rx_pending              = 0U;
    s_rx_cb                   = NULL;

    if (lwrb_init(&s_rx_ring, s_rx_buf, sizeof(s_rx_buf)) == 0U) {
        return HAL_ERR_HARDWARE;
    }

    freq = bus_clock();
    if (freq == 0U) {
        return HAL_ERR_HARDWARE;   /* 时钟查询失败 */
    }

    UartDrv_Init(&s_drv, UART2);
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = (uint32_t)cfg->baud;
    uartInitCfg.basicParameters.busClockFreq = freq;
    if (cfg->lin != 0U) {
        uartInitCfg.extendFeatures.cosplayer = UARTDRV_COSPLAY_LIN;
    }
    UartDrv_SetConfig(&s_drv, &uartInitCfg);

    UartDrv_SetTxWater(&s_drv, 0U);
    UartDrv_SetRxWater(&s_drv, 0U);
    UartDrv_EnableModule(&s_drv, true);

    /* 使能 RX 满中断 + NVIC */
    UartDrv_SetInterruptReq(&s_drv, UARTDRV_ISR_SRC_RX_FULL, true);
    hal_irq_clear_pending((uint16_t)UART2_RxTx_IRQn);
    hal_irq_enable((uint16_t)UART2_RxTx_IRQn);

    self->initialized = 1U;
    return HAL_OK;
}

static hal_status_t uart_deinit(hal_uart_t *self)
{
    if (self->initialized == 0U) {
        return HAL_ERR_NOT_INIT;
    }
    hal_irq_disable((uint16_t)UART2_RxTx_IRQn);
    UartDrv_DeInit(&s_drv);   /* 关闭硬件内部中断源 */
    (void)lwrb_reset(&s_rx_ring);
    s_rx_cb       = NULL;
    s_rx_pending  = 0U;
    self->initialized = 0U;
    return HAL_OK;
}

/* 发送: 轮询 TDRE, 带超时; 超时返回 HAL_ERR_TIMEOUT 且 written 记已写字节数 */
static hal_status_t uart_write(hal_uart_t *self, const uint8_t *data,
                               uint32_t len, uint32_t *written)
{
    uint32_t i;
    uint32_t done = 0U;

    if (written != NULL) {
        *written = 0U;
    }
    if (data == NULL) {
        return HAL_ERR_PARAM;
    }
    if (len == 0U) {
        return HAL_OK;   /* 空发送, 无操作 */
    }
    if (self->initialized == 0U) {
        return HAL_ERR_NOT_INIT;
    }

    for (i = 0U; i < len; i++) {
        uint32_t timeout = UART_TX_TIMEOUT;

        while (!UartDrv_GetStatus(&s_drv, UARTDRV_STATUS_TDRE)) {
            if (timeout == 0U) {
                self->diag.last_error = HAL_ERR_TIMEOUT;
                if (written != NULL) {
                    *written = done;
                }
                return HAL_ERR_TIMEOUT;
            }
            timeout--;
        }
        UartDrv_TxData(&s_drv, (uint16_t)data[i]);
        done++;
    }
    if (written != NULL) {
        *written = done;
    }
    return HAL_OK;
}

/* 接收: 非阻塞从环形缓冲取数据, 无数据时 read_cnt=0 且返回 HAL_OK */
static hal_status_t uart_read(hal_uart_t *self, uint8_t *data,
                              uint32_t len, uint32_t *read_cnt)
{
    uint32_t n;

    if (read_cnt != NULL) {
        *read_cnt = 0U;
    }
    if ((data == NULL) || (len == 0U)) {
        return HAL_ERR_PARAM;
    }
    if (self->initialized == 0U) {
        return HAL_ERR_NOT_INIT;
    }

    n = (uint32_t)lwrb_read(&s_rx_ring, data, (lwrb_sz_t)len);
    if (read_cnt != NULL) {
        *read_cnt = n;
    }
    return HAL_OK;
}

/* 任务上下文: 触发接收回调 (M7/M8), 需在任务/主循环周期调用 */
static void uart_poll(hal_uart_t *self)
{
    hal_uart_rx_callback_t cb;
    static uint8_t s_buf[16];   /* 持久 buffer, 回调期间有效 (M6) */

    HAL_UNUSED(self);

    cb = s_rx_cb;
    if (cb == NULL) {
        return;   /* 无回调, 数据留在 ring 供 read() 使用 */
    }
    if (s_rx_pending != 0U) {
        lwrb_sz_t n;

        /* 先清标志再排空, 排空后再补查一次, 避免丢唤醒 (M5) */
        s_rx_pending = 0U;
        while ((n = lwrb_read(&s_rx_ring, s_buf, sizeof(s_buf))) > 0U) {
            cb(s_buf, (uint32_t)n);
        }
        if (lwrb_get_free(&s_rx_ring) < (lwrb_sz_t)sizeof(s_buf)) {
            /* 排空期间又有新数据进来, 重新置位, 等下一轮再投递 */
            if (lwrb_get_full(&s_rx_ring) > 0U) {
                s_rx_pending = 1U;
            }
        }
    }
}

static void uart_set_rx_callback(hal_uart_t *self, hal_uart_rx_callback_t cb)
{
    HAL_UNUSED(self);

    s_rx_cb = cb;
    if (cb != NULL) {
        /* 若已有缓存数据, 置 pending 让 poll 尽快投递 (M5) */
        if (lwrb_get_full(&s_rx_ring) > 0U) {
            s_rx_pending = 1U;
        }
    }
}

static void uart_get_diag(hal_uart_t *self, hal_uart_diag_t *diag)
{
    if (diag != NULL) {
        /* 临界区保护: 防 ISR 并发更新计数时快照撕裂 */
        hal_irq_critical_enter();
        *diag = self->diag;
        hal_irq_critical_exit();
    }
}

static const hal_uart_ops_t hal_uart2_ops = {
    .init            = uart_init,
    .deinit          = uart_deinit,
    .write           = uart_write,
    .read            = uart_read,
    .poll            = uart_poll,
    .set_rx_callback = uart_set_rx_callback,
    .get_diag        = uart_get_diag,
};

hal_uart_t hal_uart2 = {
    .obj = {
        .name     = "UART2",
        .instance = 2U,
    },
    .ops         = &hal_uart2_ops,
    .initialized = 0U,
    .diag        = {
        .rx_err_count = 0U,
        .rx_ovf_count = 0U,
        .last_error   = HAL_OK,
    },
};
