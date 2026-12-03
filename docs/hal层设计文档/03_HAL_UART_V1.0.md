# 归元 ECU — HAL UART V1.0 详细设计

## 1. 基线、范围及迁移

源码基线 [b09c30a](https://github.com/binbinqb/guiyuan-ecu/tree/b09c30af4ce0e3571931bc210acfa6ee87da3254)：`hal_uart.h` 已有对象/Ops、init/deinit/write/read/poll/set_rx_callback/get_diag；UART2 平台使用 lwrb RX、IRQ、逐字节 TDRE 轮询 TX（循环计数超时），现版本 RX 写入失败直接丢弃新字节（仍需同步核对注释、统计和实际 ring 语义）。保留 Shell、lwrb、对象模式；改造 TX 非阻塞、诊断、严格上下文和低功耗。当前头文件还有 LIN 字段，V1.0 不支持 LIN，明确删除或兼容拒绝。普通 UART 8N1 必须，其他数据位/校验/停止位、RTS/CTS 按真实硬件/产品需求。RS485 方向控制不是本版必需。

## 2. 文件和配置

保留 `hal/include/hal_uart.h`、`hal/uart/hal_uart.c`、`hal_uart2_cvm014x.c`、`hal_uart_cmd.c`、`cfg_uart.c`，按需增加其他实例、Host。每实例静态对象，RX/TX ring 容量由 Board 定义（lwrb 实际可用容量须扣保留字节），RX 模式 IRQ 或 DMA circular；TX 模式 IRQ 或 DMA（必要时保留有界 polling 调试）。实际 baud 由 Clock 频率计算，配置校验相对误差（上限由通信双方要求确定），不硬编码频率。未启用实例不暴露空对象。配置数据保持静态，IRQ 打开前 ring 和运行标志必须有效。

## 3. 公共接口（保留调用形式）

```c
typedef struct hal_uart hal_uart_t;
typedef void (*hal_uart_rx_callback_t)(const uint8_t *data, uint32_t len);
hal_status_t hal_uart_init(hal_uart_t *self, const hal_uart_cfg_t *cfg);
hal_status_t hal_uart_deinit(hal_uart_t *self);
hal_status_t hal_uart_write(hal_uart_t *self, const uint8_t *data,
    uint32_t len, uint32_t *written);
hal_status_t hal_uart_read(hal_uart_t *self, uint8_t *data,
    uint32_t len, uint32_t *read_cnt);
hal_status_t hal_uart_set_rx_callback(hal_uart_t *self, hal_uart_rx_callback_t cb);
void hal_uart_poll(hal_uart_t *self);
hal_status_t hal_uart_flush_tx(hal_uart_t *self, time_ms_t timeout_ms);
hal_status_t hal_uart_get_diag(hal_uart_t *self, hal_uart_diag_t *diag);
```

`write()` 是非阻塞复制入 TX ring，`written` 为本次实际受理字节数（必须提供）；全受理 HAL_OK，部分/零受理因空间不足返回 BUSY，调用者只重试剩余部分。零长度在有效实例返回 HAL_OK/0，不启动硬件。不能把 accepted 当物理发送完成；`flush_tx()` 在非 ISR 且独占 TX 提交权情况下等待 ring 空、DMA idle、UART TC，完整 timeout。`read()` 为非阻塞从 ring 复制，实际读数 >0 返回 HAL_OK；无数据返回 NO_DATA/0，len=0 返回 HAL_OK/0。RX 模式二选一：pull read 或 poll callback；注册非 NULL 回调后 read 返回 NOT_READY，解除回调必须不在 poll 中。回调指针仅在回调期间有效，不保存。所有公共入口检查状态、NULL、配置合法性，底层错误不得被吞掉。

## 4. RX/TX 数据路径

```text
RX IRQ 或 DMA circular -> lwrb RX ring -> read() / poll callback（二选一）
write() -> lwrb TX ring -> TX IRQ 或 DMA -> UART shift -> TC
```

IRQ RX：ISR 读取硬件 FIFO、清错误标志并统计；SPSC，ISR 只写生产指针，任务只读消费指针。满时丢新并计数，不能由 ISR skip 最旧数据而破坏消费指针。硬件 FIFO overrun 与软件丢字节区分，错误字节处理明确（帧/奇偶异常丢弃或标记，本版默认丢弃并计数），持续故障不得死循环。ISR drain 有硬件可行上限，剩余数据需保证再次触发；poll 有字节预算并保留待处理标志，避免 Shell 吞噬整个 BCM 周期。

DMA RX（可选）：DMA 专用 circular buffer + 事件/位置推进，将新增字节安全搬入 lwrb，或使用经验证的单生产者 ring 方案。DMA half/full/idle 等事件使用一致的 producer 位置，处理回绕与重复通知；如果 DMA 可绕一整圈而软件不知，则必须通过事件计数和服务延迟限制检测丢失，不能仅用两个位置的模差冒充全部数据。缓冲区覆盖后报告 overrun，丢失部分不伪造。串口 IDLE 检测只作为采集提示，不是协议帧边界。

TX：任务为唯一生产者，IRQ/DMA 为消费者。启动发送和 TX idle 状态检查需在短临界区完成，避免 lost kick；DMA 读取 ring 连续段，直到 DMA 确认不再引用才推进消费指针。不能提前释放段给生产者覆盖。DMA TC 不代表 UART 最后 stop bit 已发出；区分排队量、已从 ring 移交、物理 idle。TX 中断关闭与重新启用需处理空队列竞争。多任务 write 使用上层 mutex/单所有者，不把全局关中断当锁。`flush_tx` 不等当前 Runtime 的 poll 才能推进底层 TX（轮询实现需主动服务）。

## 5. 生命周期及错误

UNINIT -> READY -> TX_ACTIVE/RX_ACTIVE（可同时）-> READY；失败时记录错误，若无法继续收发进入 FAULT。deinit 先关闭提交、停止硬件/DMA、禁 IRQ、等待或取消在途发送，确认无 buffer 引用后清 ring；可定义 deinit 在非空 TX 返回 BUSY，调用者先 flush 或明确受控丢弃，不能无提示清数据。上电接收应在软件状态和缓冲区初始化后才开 IRQ。诊断：rx_bytes、rx_hw_overrun、rx_sw_drop、frame/parity/break、tx_accepted、tx_dma_error、tx_drop_on_abort、ring highwater、actual_baud、last_error；计数口径明确，可饱和或自然回绕但需一致。当前 `HAL_ERR_UART_*` 沿用。错误恢复后统计不无故清零。

## 6. Shell 与时间预算

Shell `shell_tx` 接 `hal_uart_write`，按 written 处理剩余字节，不能无限循环等待空间，也不能从 ISR 输出；可使用独立有界日志发送策略，丢弃则计数。`shell_rx` 接 `read`，每轮限定字符数/命令数。批量 TX 与日志优先级策略由 Shell/上层，不在 UART 增加命令协议。以 115200 baud、8N1 为例，理论最大 11520 字节/s；256 字节 backlog 对应约22.2ms 的线速时间（不含延迟），不能让整个 Runtime 阻塞等待其完成。实际缓冲容量由峰值流量、最坏 poll 间隔和 RAM 预算确定。

低功耗：先禁止 TX，flush 或明确取消，RX 停止/保留策略由板级；UART 唤醒只按硬件能力，第一字节可能丢失，不承诺所有模式接收连续。恢复时重算 baud/复位错误状态，重新初始化 ring 前保证 DMA 停止；复位型唤醒不沿用旧软件状态。

## 7. Host 与验收

Host 模拟字节输入、TX 受理/线速完成分离、溢出、错误、DMA 分段/回绕、任务调度；用确定性注入而非真实串口时序声称通过。

| ID | 验收 |
|---|---|
| UART-01 | 实际 baud/帧格式验证；无效配置、未初始化拒绝 |
| UART-02 | RX FIFO/ring 满丢新，顺序与计数正确，SPSC 不互改指针 |
| UART-03 | pull/callback 互斥，poll 限额、回调寿命、解除回调 |
| UART-04 | TX 部分受理不丢/不重字节；空队列重新启动无 lost kick |
| UART-05 | TX DMA 分段不提前释放 ring，flush 等 TC，超时有界 |
| UART-06 | RX DMA 位置回绕、half/full/idle 重复、覆盖检测（启用时） |
| UART-07 | 初始化 IRQ 竞争、错误旗标、deinit/取消无残留 DMA |
| UART-08 | Shell 大输出、洪泛 RX 下 CAN poll/周期任务仍满足预算 |
| UART-09 | 三目标编译，真实串口持续双向、不同波特率及休眠恢复验证 |

按现有代码最小迁移，不替换 Shell/lwrb；先建立非阻塞 TX IRQ + RX IRQ 正确性，再增加实际有需求的 DMA。不能未经测试承诺 DMA circular 模式适配 CVM0146。
