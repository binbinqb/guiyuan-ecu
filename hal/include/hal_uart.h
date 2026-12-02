/**
 * @file    hal_uart.h
 * @brief   UART 通道抽象层 — 平台无关接口（OO 三件套）
 *
 * @details 本头定义 UART 通道接口，采用统一的 C 语言对象模型：
 *          - 对象 @ref hal_uart_t：首两成员 @ref hal_obj_t + vtable 指针，冻结；
 *          - 方法表 @ref hal_uart_ops_t：共享 const vtable（Linux file_operations 风格）；
 *          - inline 包装（hal_uart_write 等）：应用层唯一入口，只调 self->ops->xxx。
 *
 * @section HAL_UART_FILES 文件清单
 * | 文件 | 职责 |
 * |---|---|
 * | `hal_uart.h`                  | 本头文件, 定义 API 与数据结构 |
 * | `hal/uart/hal_uart.c`         | 框架层: 遍历 cfg_uart 表批量初始化(hal_uart_start) |
 * | `hal/uart/hal_uart_cmd.c`     | Shell 调试命令(uart list/send/info/deinit) |
 * | `hal/uart/hal_uart0_cvm014x.c` | UART0 实例 |
 * | `hal/uart/hal_uart1_cvm014x.c` | UART1 实例 |
 * | `hal/uart/hal_uart2_cvm014x.c` | UART2 实例(shell 命令入口: PTD17=RX, PTE12=TX) |
 * | `hal/uart/hal_uart3_cvm014x.c` | UART3 实例 |
 * | `cfg/cfg_uart.c/h`            | 通道配置表(纯数据, 零函数) |
 *
 * @section HAL_UART_USAGE 使用流程(以 hal_uart2 为例)
 * @code
 *   hal_uart_start();                             // 按_cfg_uart_表批量初始化(推荐)
 *   // 或单通道: hal_uart_init(&hal_uart2, &cfg); // 初始化 UART 硬件
 *   hal_uart_write(&hal_uart2, "hi\r\n", 4U, NULL); // 阻塞发送(忽略已写字节数)
 *   uint32_t n = 0U;
 *   hal_uart_read(&hal_uart2, &ch, 1U, &n);       // 非阻塞读(无数据时 n=0)
 * @endcode
 *
 * @section HAL_UART_RX 接收机制
 *   - 硬件 RX 中断收到字节后先入 lwrb 软件环形缓冲(ISR 上下文)；
 *   - 两种消费方式二选一：
 *     1. 轮询 read()：主动从环形缓冲取字节（shell 采用此方式）；
 *     2. set_rx_callback() + poll()：注册回调后由主循环 poll() 批量投递。
 *   - 环形缓冲满时"丢最旧"(丢旧保新)并计数 rx_ovf_count。
 *
 * @note    本头零 SDK 依赖；应用层/中间层只 include 本文件即可。
 * @warning 私有字段(initialized/diag)禁止外部直接读写, 统一通过 inline 包装
 *          或 hal_uart_get_diag 访问。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_uart
 */
#ifndef HAL_UART_H
#define HAL_UART_H

#include "hal_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup hal_uart UART 通道抽象层
 * @brief 统一对象 + vtable + inline 包装的 UART 通道接口
 * @ingroup hal_comm
 * @{
 */

/** @brief 波特率白名单(硬件分频可精确产生的常用速率) */
typedef enum {
    HAL_UART_BAUD_300    = 300,      /**< 300 bps   */
    HAL_UART_BAUD_1200   = 1200,     /**< 1200 bps  */
    HAL_UART_BAUD_2400   = 2400,     /**< 2400 bps  */
    HAL_UART_BAUD_4800   = 4800,     /**< 4800 bps  */
    HAL_UART_BAUD_9600   = 9600,     /**< 9600 bps  */
    HAL_UART_BAUD_115200 = 115200,   /**< 115200 bps(默认) */
    HAL_UART_BAUD_230400 = 230400,   /**< 230400 bps */
    HAL_UART_BAUD_460800 = 460800,   /**< 460800 bps */
    HAL_UART_BAUD_921600 = 921600,   /**< 921600 bps */
} hal_uart_baud_t;

/** @brief 接收模式 */
typedef enum {
    HAL_UART_RX_MODE_INTERRUPT = 0,  /**< 中断接收(当前唯一实现) */
} hal_uart_rx_mode_t;

/** @brief 硬件流控 */
typedef enum {
    HAL_UART_FLOW_NONE    = 0,       /**< 无流控(当前唯一实现) */
    HAL_UART_FLOW_RTS_CTS = 1,       /**< RTS/CTS 硬件流控(预留) */
} hal_uart_flow_t;

/** @brief UART 通道配置 */
typedef struct {
    hal_uart_baud_t    baud;      /**< 波特率, 见 @ref hal_uart_baud_t */
    hal_uart_rx_mode_t rx_mode;   /**< 接收模式 */
    hal_uart_flow_t    flow;      /**< 硬件流控 */
    uint8_t            lin;       /**< 0=普通 UART, 1=LIN 模式 */
} hal_uart_cfg_t;

/** @brief 默认配置: 115200-8N1, 中断接收, 无流控, 普通 UART */
#define HAL_UART_CFG_DEF { \
    .baud = HAL_UART_BAUD_115200, .rx_mode = HAL_UART_RX_MODE_INTERRUPT, \
    .flow = HAL_UART_FLOW_NONE, .lin = 0U }

/**
 * @brief 接收回调
 * @param data 接收数据(指向适配层静态缓冲, 回调内立即消费, 不可存引用)
 * @param len  数据长度(字节)
 * @details 在主循环 poll() 上下文调用；与 read() 轮询方式二选一。
 */
typedef void (*hal_uart_rx_callback_t)(const uint8_t *data, uint32_t len);

/** @brief 通道诊断统计信息 */
typedef struct {
    uint32_t     rx_err_count;  /**< 硬件接收错误计数(帧/奇偶/断) */
    uint32_t     rx_ovf_count;  /**< 环形缓冲溢出计数(丢最旧次数) */
    hal_status_t last_error;    /**< 最近一次错误码 */
} hal_uart_diag_t;

/** @brief UART 对象前向声明 */
typedef struct hal_uart hal_uart_t;

/**
 * @brief UART 方法表（vtable，共享 const）
 * @details 所有实例共用一张方法表；新增方法只能追加在末尾，字段顺序冻结。
 *          每个函数指针的首参均为对象自身 @p self。
 */
typedef struct hal_uart_ops {
    /** @brief 初始化硬件 + 配置波特率/模式
     *  @param self 对象 @param cfg 通道配置, 不得为 NULL
     *  @retval HAL_OK 成功；@ref HAL_ERR_PARAM / @ref HAL_ERR_ALREADY_INIT /
     *          @ref HAL_ERR_HARDWARE(时钟异常) */
    hal_status_t (*init)(hal_uart_t *self, const hal_uart_cfg_t *cfg);
    /** @brief 反初始化, 关闭中断并清环形缓冲
     *  @retval HAL_OK 成功 */
    hal_status_t (*deinit)(hal_uart_t *self);
    /** @brief 阻塞发送
     *  @param data 待发送数据, 不得为 NULL @param len 长度(字节)
     *  @param written [out] 实际写入字节数, 可 NULL(不关心时)
     *  @retval HAL_OK 成功；@ref HAL_ERR_PARAM / @ref HAL_ERR_NOT_INIT /
     *          @ref HAL_ERR_TIMEOUT(超时, written 记已写字节数) */
    hal_status_t (*write)(hal_uart_t *self, const uint8_t *data,
                          uint32_t len, uint32_t *written);
    /** @brief 非阻塞接收(从环形缓冲取)
     *  @param data 接收缓冲, 不得为 NULL @param len 期望长度(字节)
     *  @param read_cnt [out] 实际读出字节数, 可 NULL(不关心时)
     *  @retval HAL_OK 成功(无数据时 read_cnt=0, 非错误)；@ref HAL_ERR_PARAM /
     *          @ref HAL_ERR_NOT_INIT */
    hal_status_t (*read)(hal_uart_t *self, uint8_t *data,
                         uint32_t len, uint32_t *read_cnt);
    /** @brief 主循环调用: 批量投递接收回调(无回调时 no-op) */
    void (*poll)(hal_uart_t *self);
    /** @brief 注册接收回调(传 NULL 注销) */
    void (*set_rx_callback)(hal_uart_t *self, hal_uart_rx_callback_t callback);
    /** @brief 读取诊断统计 */
    void (*get_diag)(hal_uart_t *self, hal_uart_diag_t *diag);
} hal_uart_ops_t;

/**
 * @brief UART 对象
 * @details 首两成员顺序冻结（@ref hal_obj_t + ops 指针），后续字段只追加不改序。
 *          @warning 私有字段(initialized/diag)禁止外部直接读写, 统一通过
 *          inline 包装或 hal_uart_get_diag 访问。
 */
struct hal_uart {
    hal_obj_t            obj;          /**< 基类(name + instance)，首成员冻结 */
    const hal_uart_ops_t *ops;         /**< 方法表 vtable，次成员冻结 */
    /* ── 私有状态 ─────────────────────────────────────────── */
    uint8_t              initialized;  /**< 硬件已初始化标志 */
    hal_uart_diag_t      diag;         /**< 通道诊断统计 */
};

/** @brief UART0 实例 */
extern hal_uart_t hal_uart0;
/** @brief UART1 实例 */
extern hal_uart_t hal_uart1;
/** @brief UART2 实例(shell 命令入口) */
extern hal_uart_t hal_uart2;
/** @brief UART3 实例 */
extern hal_uart_t hal_uart3;

/* ── 框架层入口(实现在 hal/uart/hal_uart.c) ─────────────────── */

/**
 * @brief  按 cfg_uart_channels[] 表初始化所有 UART 通道
 * @return @ref hal_status_t
 * @retval HAL_OK           全部通道初始化成功
 * @retval HAL_ERR_HARDWARE 至少一个通道初始化失败(单通道失败不中断, 继续其余)
 * @pre    hal_gpio_init() 已执行(UART 引脚已配 ALT 复用)
 * @note   UART2 是 hal_sh Shell 入口, 须先本函数再 hal_sh_port_init()。
 */
hal_status_t hal_uart_start(void);

/* ── inline 包装（应用层唯一入口，不直接摸 self->ops） ─────────── */

/** @brief 初始化硬件 @note 本函数仅转发 self->ops->init */
static inline hal_status_t hal_uart_init(hal_uart_t *self,
                                         const hal_uart_cfg_t *cfg)
{
    return self->ops->init(self, cfg);
}

/** @brief 反初始化 @note 本函数仅转发 self->ops->deinit */
static inline hal_status_t hal_uart_deinit(hal_uart_t *self)
{
    return self->ops->deinit(self);
}

/** @brief 阻塞发送 @note 本函数仅转发 self->ops->write */
static inline hal_status_t hal_uart_write(hal_uart_t *self, const uint8_t *data,
                                          uint32_t len, uint32_t *written)
{
    return self->ops->write(self, data, len, written);
}

/** @brief 非阻塞接收 @note 本函数仅转发 self->ops->read */
static inline hal_status_t hal_uart_read(hal_uart_t *self, uint8_t *data,
                                         uint32_t len, uint32_t *read_cnt)
{
    return self->ops->read(self, data, len, read_cnt);
}

/** @brief 主循环批量投递接收回调 @note 本函数仅转发 self->ops->poll */
static inline void hal_uart_poll(hal_uart_t *self)
{
    self->ops->poll(self);
}

/** @brief 注册接收回调 @note 本函数仅转发 self->ops->set_rx_callback */
static inline void hal_uart_set_rx_callback(hal_uart_t *self,
                                            hal_uart_rx_callback_t callback)
{
    self->ops->set_rx_callback(self, callback);
}

/** @brief 读取诊断统计 @note 本函数仅转发 self->ops->get_diag */
static inline void hal_uart_get_diag(hal_uart_t *self, hal_uart_diag_t *diag)
{
    self->ops->get_diag(self, diag);
}

/** @} */ /* end of defgroup hal_uart */

#ifdef __cplusplus
}
#endif

#endif /* HAL_UART_H */
