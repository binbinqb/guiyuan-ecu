# 归元 ECU — HAL SPI V1.0 详细设计

## 1. 范围

SPI master，多个 bus、每总线多个静态 device，普通全双工，CPOL/CPHA、MSB/LSB（按硬件能力）、8-bit word 首版、片选、发送/接收/交换，组合事务保持 CS，轮询或按需求 IRQ/DMA。RF、外部 Flash、移位寄存器、智能驱动芯片等协议由器件驱动负责。暂不做 slave、QSPI、多线协议、独立 HAL DMA；16-bit 等仅有实际需求并验证字宽语义后扩展。

## 2. 文件与资源

`hal/include/hal_spi.h`、`hal/spi/hal_spi[_cvm014x|_host|_cmd].c`、板级 `cfg_spi.c/.h`。总线静态对象持有 SDK controller、active device、busy、IRQ/DMA 配置、诊断；设备静态对象绑定总线、GPIO CS 或平台原生 CS 资源、mode、最大 SCK、bit order、dummy byte、CS setup/hold/inactive 时间。公共 API 不暴露 SDK；同一 bus 所有 device 操作串行。平台确认实际可用 CS、传输宽度、时钟分频、DMA 请求映射。GPIO 软件片选必须为片内且执行时间可控；不能把依赖同一 SPI 的扩展器当 CS。

## 3. 接口与配置

```c
typedef struct hal_spi hal_spi_t;
typedef struct hal_spi_device hal_spi_device_t;
typedef enum { HAL_SPI_MODE0=0, HAL_SPI_MODE1, HAL_SPI_MODE2, HAL_SPI_MODE3 } hal_spi_mode_t;
typedef struct {
    const uint8_t *tx;
    uint8_t *rx;
    uint32_t len;
} hal_spi_segment_t;

hal_status_t hal_spi_init(hal_spi_t *self);
hal_status_t hal_spi_deinit(hal_spi_t *self);
hal_status_t hal_spi_transfer(hal_spi_device_t *dev,
    const hal_spi_segment_t *segments, uint16_t count, time_ms_t timeout_ms);
hal_status_t hal_spi_get_diag(hal_spi_t *self, hal_spi_diag_t *diag);
```

设备描述符在 Board/平台配置静态创建；8-bit `len` 为字节数。TX NULL 表示按设备 dummy byte 发送、RX NULL 表示丢弃接收，但仍正确排空 FIFO；两者均 NULL 不接受。禁止未验证的 buffer 重叠、零长度、无效片选及非法 mode。`count` 有板级上限。整个调用保持同一片选有效，每个 segment 之间可存在有界间隔，不释放 CS；若器件要求连续无间隔时钟，则必须验证硬件能力，否则返回 NOT_SUPPORTED，不承诺任意时序。需要不同片选脉冲的器件命令分成独立事务。CS 极性由设备配置定义；若使用 GPIO 的逻辑反相，则约定 1=assert，不能再次取反。SCK 实际值不得超过设备上限，支持频率误差策略由 device 配置明确。

示例（命令后读取）：

```c
uint8_t cmd[2] = { command, address };
uint8_t data[4];
const hal_spi_segment_t s[] = {
    { .tx=cmd, .rx=NULL, .len=sizeof(cmd) },
    { .tx=NULL, .rx=data, .len=sizeof(data) }
};
ret = hal_spi_transfer(&sensor, s, 2U, timeout_ms);
```

`HAL_OK` = 所有字节交换结束、最后一位实际发送完成、CS 已按 hold 时间释放，控制器和 DMA 不再引用 buffer；不是仅 TX FIFO 空或 DMA TC。失败时器件可能已接受部分数据，器件驱动决定恢复，不自动重发写命令。

## 4. 运行过程

```text
IDLE -> claim bus -> 等上一事务彻底结束 -> configure device
     -> assert CS -> setup -> segment 0..N -> drain RX / wait shift idle
     -> hold -> deassert CS -> inactive -> release bus
错误 -> 停止本通道 DMA/IRQ/硬件 -> 安全释放 CS（按器件要求） -> IDLE/FAULT
```

切换设备时只有在控制器空闲且所有 CS 非有效才允许修改 mode/divider，避免 SCK 毛刺触发设备。设备之间不允许混用配置。超时覆盖总事务及等待（恢复/清理另有有界预算）；使用权威 raw timebase，不用 CPU 循环计数。SPI 没有通用 ACK，不因为发送成功就认为从设备正常；器件层核对响应/CRC/状态。RX overflow、mode fault 等用 `hal_comm.h` 已有 SPI 错误码，记录失败 segment/已确认字节、DMA/IRQ 错误及 SCK 实际配置。若不能证明安全停止，则 FAULT 并阻止下一事务。

## 5. 异步、DMA 与资源

按实际 SPI 负载决定是否实现下列接口；如果设备需要高吞吐连续传输，首选内部 DMA，不引入通用 `hal_dma.h`。

```c
typedef void (*hal_spi_done_cb_t)(hal_spi_device_t *dev,
    uint32_t handle, hal_status_t result, void *user);
hal_status_t hal_spi_transfer_async(hal_spi_device_t *dev,
    const hal_spi_segment_t *segments, uint16_t count,
    time_ms_t timeout_ms, uint32_t handle, hal_spi_done_cb_t cb, void *user);
hal_status_t hal_spi_cancel(hal_spi_t *self, uint32_t handle);
void hal_spi_poll(hal_spi_t *self);
```

每 bus 同时最多一在途事务；无通用 TX 队列。`HAL_OK` 仅受理，拒绝不发回调。句柄由调用方确保单 bus 在途唯一；取消请求与自然完成竞态以唯一终态为准。回调在 poll，不在 DMA ISR；poll 最坏延迟纳入 deadline 和 CS 时序预算。长传输使用 DMA 时确认 RX 通道先准备、清旧标志、配置源/目的地址及宽度、启动顺序和全双工同步；RX NULL 仍要消费接收，TX NULL 要有安全的 dummy 源。DMA 双通道中任一失败，停止整个 SPI 事务；不得只等 TX DMA 完成。DMA 缓冲区/描述符保持到确认；缓存、对齐、RAM 可访问性按平台验证。禁止阻塞式 transfer 与异步在同 bus 并发；多任务外层串行，不在全局 IRQ mask 内等待。

## 6. 低功耗、Host 和 Shell

休眠/复位前禁止新事务、完成或取消，检查 SPI shift idle、DMA 无活动、CS 均非有效；唤醒后时钟与设备配置重新验证，设备电源丢失由器件驱动重新初始化。Host 模拟按 CS 组织的事务、模式与 dummy、全双工数据、设备响应、超时、取消竞态；不声称能验证实际时序。Shell `spi list/diag`；`spi xfer` 仅受控调试，不允许访问生产运行中的器件。

## 7. 验收

| ID | 验收 |
|---|---|
| SPI-01 | mode0..3、SCK、CS 极性/时序在支持范围内实测；不支持配置拒绝 |
| SPI-02 | 多 device 不串扰，切换配置时 CS 均释放 |
| SPI-03 | TX-only/RX-only/全双工、多个 segment 保持 CS，dummy 正确 |
| SPI-04 | DMA/IRQ 结束后检查真实移位完成；RX FIFO 不溢出 |
| SPI-05 | 任一阶段超时/错误/取消后 CS 与 buffer 安全；故障不可恢复则阻止新事务 |
| SPI-06 | 异步受理/取消/完成竞争恰好一次，单总线 busy 行为正确（启用时） |
| SPI-07 | 静态 DMA 与 timer/ADC/UART 无冲突；无全局 DMA 重置 |
| SPI-08 | 睡眠、外设复位、时钟恢复不保留伪有效状态 |
| SPI-09 | 三目标构建；Host 故障注入；台架逻辑分析仪及吞吐/CPU/RAM 记录 |

实施前核对 CVM0146 SDK 是否支持原生 CS 跨 segment 保持、RX/TX DMA 同步、实际 idle 状态等；若无法满足则采用软件 CS 或明确能力限制。接口不使用未验证 SDK 名称。
