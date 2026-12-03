# 归元 ECU — HAL I2C V1.0 详细设计

## 1. 范围及依赖

面向 CVM0146 的 I2C master，同一总线多从设备，7-bit 地址，写、读、组合事务、Repeated START、明确 STOP、NACK/仲裁/超时诊断及有界恢复。PCA9555/TCA9539、EEPROM、其他器件驱动通过统一接口访问，不在 I2C 层实现寄存器业务。V1.0 不做 slave、10-bit 地址、SMBus/PEC、多主重试策略；多主环境须单独验证，默认产品为单主。首版轮询可用，IRQ/DMA 按实际负载增量实现；没有独立 HAL DMA。

依赖 Clock、GPIO/PinMux、IRQ、Reset、权威 raw timebase；Board 唯一分配控制器、SCL/SDA、外部上拉、IRQ、DMA。I2C 先于外部 GPIO 初始化；恢复操作不能调用依赖此 I2C 的扩展 GPIO。

## 2. 文件及对象

```text
hal/include/hal_i2c.h
hal/i2c/hal_i2c.c              # 公共参数检查和派发，必要时才建立
hal/i2c/hal_i2c_cvm014x.c      # SDK/状态机，内部 IRQ/DMA
hal/i2c/hal_i2c_cmd.c
hal/i2c/hal_i2c_host.c
platform/boards/<board>/cfg_i2c.c/.h
```

每个实际控制器一个静态对象；公共头仅前置声明，Board 通过平台定义创建对象；器件驱动持有 `hal_i2c_t *bus` 与 `uint8_t addr7`。相同地址可出现在不同 bus；同一 bus 的设备地址冲突由 Board 验证。`hal_i2c0` 仅为逻辑名称示例，需与 SDK 实际控制器对应。总线配置：目标 SCL Hz、上升/下降时间约束、默认超时、允许恢复、实现模式（平台配置）。V1.0 固定总线速度，不在每次访问中修改。

## 3. 公共接口候选

沿用 Master 规范的时间/状态类型。

```c
typedef struct hal_i2c hal_i2c_t;
typedef enum { HAL_I2C_WRITE = 0, HAL_I2C_READ } hal_i2c_dir_t;
typedef struct {
    hal_i2c_dir_t dir;
    union { const uint8_t *tx; uint8_t *rx; } data;
    uint32_t len;
} hal_i2c_msg_t;

hal_status_t hal_i2c_init(hal_i2c_t *self);
hal_status_t hal_i2c_deinit(hal_i2c_t *self);
hal_status_t hal_i2c_transfer(hal_i2c_t *self, uint8_t addr7,
    const hal_i2c_msg_t *msgs, uint16_t count, time_ms_t timeout_ms);
hal_status_t hal_i2c_recover(hal_i2c_t *self, time_ms_t timeout_ms);
hal_status_t hal_i2c_get_diag(hal_i2c_t *self, hal_i2c_diag_t *diag);
```

`hal_i2c_diag_t`：state、last_error、failed_msg、failed_byte（无法确定时用明确 invalid 值）、addr7、NACK 地址/数据阶段、仲裁丢失、超时、总线卡死、恢复次数/失败次数、actual_scl_hz。不要将未完成字节数报告为精确已写入器件的数据。所有非空消息长度 >0；不支持地址探测零长度消息，若确需扫描需独立调试接口并确认设备安全。拒绝保留地址范围（默认普通 0x08..0x77）、非法方向、NULL buffer、过大消息数/长度；实际最大值由平台配置。最后一个消息一定 STOP，中间每个消息产生重复 START，不自动插入 STOP。连续写消息不会自动拼接，寄存器地址和 payload 由器件构造连续缓冲。事务不可跨 API 保持总线占用。

```c
/* PCA955x 读两个输入寄存器，具体寄存器由芯片驱动定义。 */
uint8_t reg = 0x00U, raw[2];
const hal_i2c_msg_t m[] = {
    { .dir=HAL_I2C_WRITE, .data.tx=&reg, .len=1U },
    { .dir=HAL_I2C_READ,  .data.rx=raw,  .len=2U }
};
ret = hal_i2c_transfer(bus, addr7, m, 2U, timeout_ms);
/* 只有 HAL_OK 才使用 raw；失败时不更新有效输入快照。 */
```

`HAL_OK` 表示整个事务结束且 STOP/总线释放已确认；失败可能产生部分外部副作用，不自动重试写操作。timeout 是完整事务的硬件等待总预算（包括 bus idle/START/clock stretching/STOP），不逐字节重置；0 非法，最大跨度按 Master。异常停止另有有界清理预算，文档须公布实际最大阻塞时间。BUSY 表示本地资源已被占用，物理总线未空闲按超时/硬件故障诊断，不无限等待。

## 4. 传输状态机

```text
UNINIT -> IDLE -> BUS_WAIT -> START/ADDR -> TX/RX -> RESTART -> ... -> STOP -> IDLE
                        \-> ERROR -> ABORT/CLEANUP -> IDLE 或 FAULT
FAULT -> 显式 recover -> IDLE 或 FAULT
```

实现可同步调用 SDK，但必须审查 SDK 是否允许重复 START、不生成中间 STOP、最后读字节 NACK、STOP 等待、仲裁异常；不要将单独 write+read 伪装成组合事务。地址传给 HAL 为未左移的 7-bit 值，平台唯一负责转换 SDK 需要的表示。Clock stretching 必须受限于完整 deadline；NACK 与 arbitration loss 分别返回现有 `HAL_ERR_I2C_NACK`、`HAL_ERR_I2C_ARBITR`。仲裁丢失后释放总线，不向其他 master 的事务强行发 STOP。若硬件不能安全终止/恢复，不开放新事务，报告 FAULT。

## 5. 总线恢复

仅允许单主、无在途事务、Board 允许且 SCL/SDA 可切换开漏的控制器。先停止请求、关本通道 IRQ/DMA、尝试正常 STOP；判定 SCL/SDA 电平。若 SDA 被拉低且 SCL 可释放，按 I2C bus-clear 原理最多 9 次开漏 SCL 脉冲（每次等待 SCL 实际释放且有超时）；确认释放后按器件/规范生成 STOP，再恢复 PinMux、重建 I2C 时序和状态。禁止推挽拉高、无限脉冲、在 SCL 被持续拉低时强制驱动。恢复失败则 FAULT；外置器件 RESET/电源循环由 Board/器件驱动授权，不在总线层擅自操作。恢复后通知器件驱动其影子状态可能无效，重新同步 PCA955x 输出/方向缓存。总线恢复不保证从机寄存器未变化。

## 6. 并发、异步与低功耗

默认单 Runtime 所有者；多任务必须在事务外串行化，同一芯片输出影子 RMW 也须覆盖整个读改写过程。锁不得跨回调。同步接口在任务或启动主上下文，非 ISR；若 SDK 用中断完成，同步等待不得屏蔽所需 IRQ。可选异步接口 `hal_i2c_transfer_async(self, addr7, msgs, count, timeout_ms, handle, cb)` + `hal_i2c_cancel(self, handle)` + `hal_i2c_poll(self)`；只有实际需要才实现。描述符与 buffer 保持到完成回调，受理仅一次最终结果；完成在 poll，不在 ISR。取消不得在 DMA/控制器仍使用 buffer 时返回已取消。停止/休眠前关闭准入、等待/取消、确认释放总线；唤醒后重新确认时钟、PinMux、总线和设备影子状态，禁止自动重放写入。

## 7. Host 与 Shell

Host 以 bus+addr 注册静态设备模型，模拟 START/RESTART/STOP 顺序、寄存器地址自增、NACK、仲裁、clock stretching、卡线、时间回绕。可为 PCA955x 写寄存器模型验证 GPIO，不需要真实 I2C 时钟。Shell `i2c list/diag` 默认只读；`i2c read/write/recover` 仅在受控台架，扫描不是量产功能，不访问未知具有副作用的寄存器。

## 8. 验收与实施

| ID | 验收 |
|---|---|
| I2C-01 | 初始化失败不启动依赖的扩展 GPIO；非法地址/消息/长度/超时拒绝 |
| I2C-02 | 7-bit 地址转换正确；逻辑分析仪确认组合读无中间 STOP，最后 NACK/STOP 正确 |
| I2C-03 | NACK 地址/数据阶段和仲裁丢失可区分；错误后无隐藏重试 |
| I2C-04 | SCL stretching/总线卡死/STOP 超时在预算内返回，故障状态明确 |
| I2C-05 | bus clear 开漏时序、SDA/SCL 故障注入、恢复失败保持 FAULT |
| I2C-06 | PCA9555/TCA9539 方向/输出影子写失败不假成功，读失败无有效快照 |
| I2C-07 | 同总线互斥、独立总线不串扰；若启用异步，完成唯一、取消后 buffer 安全 |
| I2C-08 | 睡眠/复位拒绝在途事务；恢复后正确读写，不重放旧写 |
| I2C-09 | Host/BareMetal/FreeRTOS 构建，台架实测 SCL、上拉/负载条件、最大阻塞 |

先核对 SDK master 事务接口和真实控制器数/时钟分频/引脚；实现同步读写+组合事务→错误/恢复→外部 GPIO 联调→必要时 IRQ/DMA。记录 [I2C 规范 UM10204](https://www.nxp.com/docs/en/user-guide/UM10204.pdf) 对照项（此处仅参考链接，未逐页审阅）。不编造 CVM0146 I2C 寄存器或 DMA 能力。
