# 归元 ECU：HAL CAN 定版与 CAN / Power 软件架构设计规范

> 文档版本：V1.0（设计基线，待实现及验收）  
> 日期：2026-12-02  
> 适用项目：guiyuan-ecu / CVM0146 / BCM 等汽车 ECU  
> 运行目标：BareMetal、FreeRTOS、Host（PC-SIL）  
> 仓库：https://github.com/binbinqb/guiyuan-ecu  
> 源码审查参考提交：`7a62f78e33f86c4fc61bffa5095a023fada27d34`

本文汇总此前讨论中已经明确的架构决策，作为 HAL CAN V1.0 的接口收敛与实施依据，并明确后续 CanIf、CanSM、CanNm、HAL CANTRCV、HAL Power、Power Manager 的职责。它不是完整 AUTOSAR 实现规范，也不是已通过量产验证的发布记录。

## 1. 核心设计决策

| 设计项 | 决策 |
| --- | --- |
| 通信类型 | HAL CAN 与 CanIf 仅面向经典 CAN；不为 CAN FD 预留接口或负载空间 |
| CAN FD | 后续独立建设 HAL CANFD、CanFdIf，允许复用公共库；同一物理控制器不得被两个驱动同时占用 |
| 接收方式 | MB、硬件 RX FIFO 均纳入 V1.0；MB + FIFO 混合模式按硬件能力实现 |
| HAL 对象模型 | 保留静态 Device Object + Ops、板级 C 配置和链接期选择，不增加通用设备管理框架 |
| 多控制器 | HAL 能驱动独立的多个物理实例，但不负责跨控制器协调；网络管理归 CanSM |
| 收发器 | 独立 HAL CANTRCV；不将 STB、EN 等收发器业务混入 HAL CAN |
| 报文抽象 | CanIf 负责逻辑 PDU、路由、收发控制及必要的软件发送缓冲 |
| 网络管理 | CanNm 负责 NM 协议和网络休眠/唤醒语义；不负责 MCU 物理唤醒 |
| ECU 电源 | Power Manager 管理整机电源策略；HAL Power 执行 MCU 低功耗操作 |
| 时基 | 自由运行硬件计数器是权威时间源；SysTick / RTOS Tick 仅用于调度及唤醒 |
| 运行模型 | 公共非阻塞 run/poll；裸机、FreeRTOS、Host 共用上层代码 |
| 调试 | 保留各 HAL 模块自己的 Shell 命令，配置裁剪；不为命令拆目录而暴露内部实现 |
| Host | 第三个正式运行目标，不只是单元测试的临时替身 |
| 实施纪律 | 不为目录树创建空模块；不因未来需求提前扩展接口；每个阶段独立验证 |

## 2. 总体架构与依赖关系

```mermaid
flowchart TB
    APP[Application / Signal / ECU Manager]
    PM[Power Manager：ECU电源策略]
    NM[CanNm：网络管理]
    SM[CanSM：通信状态管理]
    COM[DBC_Comm]
    UDS[UDS / ISO-TP]
    IF[CanIf：报文接口与路由]
    CAN[HAL CAN：单控制器驱动]
    TRCV[HAL CANTRCV：单收发器驱动]
    PWR[HAL Power：MCU低功耗]
    CLK[HAL Clock / HAL CPU]
    RT[Runtime：BareMetal / FreeRTOS / Host]
    APP --> PM
    APP --> COM
    APP --> UDS
    PM <--> NM
    PM <--> SM
    NM <--> IF
    SM <--> IF
    COM <--> IF
    UDS <--> IF
    IF <--> CAN
    IF <--> TRCV
    PM --> RT
    RT --> PWR
    PWR --> CLK
```

图中双向箭头表示请求及状态通知，不代表源代码允许循环依赖。HAL 不包含 CanIf、CanSM、CanNm、Power Manager 的头文件；通过回调或事件向上报告。CanNm 不直接操作控制器和收发器，CanSM 通过 CanIf 完成逻辑网络到硬件的控制映射。Power Manager 与 CanNm、CanSM 的交互由公共接口及状态通知完成，不直接读取它们的内部状态。

Core、Stack、Services 及业务代码不得直接调用 CVM0146 SDK 或 FreeRTOS 私有接口。硬件实现和运行后端承担平台差异。对于 Clock、Reset 等高度依赖 SoC 的初始化配置，不强行将所有硬件枚举抽象成跨 MCU 标准。

### 2.1 职责矩阵

| 模块 | 管理对象 | 核心职责 | 不负责 |
| --- | --- | --- | --- |
| HAL CAN | 单个 CAN 控制器 | 初始化、MB/FIFO、过滤、收发、中断、队列、发送确认、硬件状态、硬件唤醒 | PDU、网络策略、跨通道管理、收发器控制 |
| HAL CANTRCV | 单个物理收发器 | Normal/Standby/Sleep 等模式、控制引脚、唤醒检测 | NM 协议、多个网络协调、整机电源策略 |
| CanIf | 逻辑通道及 PDU | 硬件映射、软件过滤、路由、发送缓冲、确认分发、PDU 模式 | DBC 解析、NM 状态机、恢复策略 |
| CanSM | 逻辑 CAN 网络 | 控制器/收发器协调、通信状态、Bus-Off 恢复策略 | NM 报文解析、MCU 休眠 |
| CanNm | 配置了 NM 的逻辑网络 | NM 报文、网络请求/释放、网络保持、睡眠协商、网络唤醒 | 物理唤醒检测、MCU 电源控制 |
| DBC_Comm | 业务 CAN 报文 | 周期发送、错相、信号编解码、超时 | 硬件邮箱、总线恢复 |
| ISO-TP / UDS | 诊断连接 / 诊断服务 | 分段、流控、协议时序、诊断服务 | CAN 硬件资源调度 |
| Power Manager | 整个 ECU | 休眠仲裁、模块协调、唤醒验证、恢复及取消休眠 | MCU 寄存器操作 |
| HAL Power | MCU 电源控制器 | 模式切换、硬件唤醒源、标志、保持与恢复 | 车辆业务、NM、NvM 决策 |
| Runtime | 执行上下文 | 调度、等待、事件唤醒、与 OS 协调进入低功耗 | ECU 休眠策略 |

## 3. 目录与工程组织

沿用现有 HAL 模块内聚的方式，不做无必要的目录迁移。以下是目标目录，未实现模块不提前创建空文件。

```text
guiyuan-ecu/
├── core/                         # time / periodic / scheduler / queue / event
├── ports/
│   ├── baremetal/
│   ├── freertos/
│   └── host/
├── hal/
│   ├── include/
│   │   ├── hal_comm.h
│   │   ├── hal_can.h
│   │   ├── hal_cantrcv.h
│   │   ├── hal_power.h
│   │   ├── hal_clock.h
│   │   └── ...
│   ├── can/
│   │   ├── hal_can.c
│   │   ├── hal_can0_cvm014x.c     # 现有实现，按实际复用需求提取公共代码
│   │   └── hal_can_cmd.c
│   ├── cantrcv/                  # 后续：器件实现及调试命令
│   ├── power/                    # 后续：MCU低功耗实现及调试命令
│   ├── gpio/
│   ├── uart/
│   ├── clock/
│   ├── irq/
│   ├── sh/
│   └── lwrb/
├── platform/
│   ├── cvm0146/
│   ├── host/
│   └── boards/
│       └── cvm0146_evb/          # cfg_can、cfg_gpio、cfg_irq 等硬件配置
├── drivers/                     # RS2260、TCA9539、HSD/LSD 等外部器件
├── services/
│   ├── canif/
│   ├── cansm/
│   ├── power/
│   └── ...
├── stack/
│   ├── cannm/
│   ├── dbc_comm/
│   ├── isotp/
│   ├── uds/
│   └── ...
├── project/
│   ├── cvm0146_can_diag/
│   └── bcm/                     # 逻辑网络/PDU/NM/Power 策略配置与业务
├── tests/                        # Unit / Integration / SIL / HIL
├── scripts/
└── docs/
```

保留现有 Keil MDK + AC6、Kconfig、defconfig 和工程生成流程。Host 使用 GCC/Clang，通过公共构建描述保证源码选择一致。不要为了统一工具链强制替换已能工作的 Keil 工程。

## 4. HAL CAN V1.0 范围

### 4.1 必须实现

- 经典 CAN 数据帧，标准 11-bit ID、扩展 29-bit ID、0~8 字节负载。
- 单控制器独立对象、板级配置、初始化、启动、停止、反初始化。
- 硬件 RX MB 和 RX FIFO；过滤器、接收中断、软件 RX 队列及有界 poll。
- TX 多邮箱、BUSY 返回、逐请求发送确认及失败/取消通知。
- RX 原始时间戳、控制器状态、总线错误状态、诊断统计。
- Bus-Off 硬件检测及受控恢复操作。
- CAN 控制器硬件唤醒接口，按具体硬件能力实现，不能虚报支持。
- Shell 调试功能；裸机、FreeRTOS、Host 公共接口和契约验证。

### 4.2 明确不做

CAN FD、BRS、ESI、64 字节负载、FD 数据段时序；RTR 远程帧首版不支持（必须明确拒绝或过滤，不将其伪装成数据帧）；PDU 路由、DBC、ISO-TP、网络管理、跨控制器通信策略、软件 TX 排队策略、整机低功耗、收发器控制均不属于 HAL CAN。

混合模式仅在 CVM0146 对应实例硬件与 SDK 支持、资源预算可满足且台架验证通过后启用。若硬件不支持，返回 `HAL_ERR_NOT_SUPPORTED`，不静默降级到其他模式。

## 5. HAL CAN 公共数据模型

以下 C 声明为定版接口候选，需与当前代码、SDK 类型及编译器验证后一次性落实，不代表仓库已经实现。保留现有命名风格和 `hal_status_t`；除明确必要的变更外不重写驱动。

### 5.1 帧格式

```c
#define HAL_CAN_MAX_DLC 8U

typedef enum {
    HAL_CAN_ID_STD = 0,
    HAL_CAN_ID_EXT = 1
} hal_can_id_type_t;

typedef struct {
    uint32_t id;
    uint32_t timestamp_raw;
    uint8_t  id_type;
    uint8_t  dlc;
    uint8_t  data[HAL_CAN_MAX_DLC];
} hal_can_frame_t;
```

`id_type` 只允许上述枚举值，实际字段采用 `uint8_t` 控制内存。标准 ID 最大 `0x7FF`，扩展 ID 最大 `0x1FFFFFFF`。发送时 `timestamp_raw` 不参与硬件发送；接收时必须填写。DLC 0~8 为实际数据字节数，超限 TX 参数错误；硬件若接收到特殊 DLC 编码，必须有明确拒绝/转换规则，不能无说明地截断。

普通 Cortex-M 32-bit ABI 下预计结构体为 20 B，需通过目标编译器 `sizeof` 验证；不使用 packed 强行压缩。32 帧软件队列若采用现有 `(N+1)*sizeof(frame)` 字节分配方式，预计 660 B，另计控制块、邮箱、诊断、栈等。容量根据每个实例的峰值流量与最长服务延迟确定。

### 5.2 硬件过滤与接收模式

```c
typedef enum {
    HAL_CAN_RX_MODE_MB = 0,
    HAL_CAN_RX_MODE_FIFO,
    HAL_CAN_RX_MODE_MIXED
} hal_can_rx_mode_t;

typedef struct {
    uint32_t id;
    uint32_t mask;
    hal_can_id_type_t id_type;
} hal_can_filter_t;

typedef struct {
    uint32_t baudrate;
    hal_can_rx_mode_t rx_mode;
    const hal_can_filter_t *mb_filters;
    uint16_t mb_filter_num;
    const hal_can_filter_t *fifo_filters;
    uint16_t fifo_filter_num;
    uint8_t tx_mb_num;
} hal_can_cfg_t;
```

过滤器统一定义为 mask=1 必须匹配、mask=0 不关心；STD/EXT 类型独立匹配。平台负责寄存器编码，不向 CanIf 暴露 FlexCAN 专属格式。上述结构替代现有只有 `fifo_enable` 的 `hal_can_mb_cfg_t`，不为 FD 增加额外字段。

配置要求：启用的接收路径必须提供合法过滤表；空表、全收过滤、重复/重叠过滤分别定义明确含义，不依赖隐式默认行为。无效 ID、mask、模式、波特率、邮箱数量及共享 RAM 超限应在初始化前拒绝，禁止静默截断。FIFO 与 MB 的匹配优先级、过滤器表达能力、数据 RAM 分配、硬件深度由平台核实；无法实现配置语义时应明确报错。

硬件配置归板级 `cfg_can.c/.h`。CanIf 的 PDU 路由表归产品工程，两套配置不可混用；后续允许生成器从同一报文定义生成并校验硬件过滤及软件路由。

### 5.3 控制器状态与总线错误状态

```c
typedef enum {
    HAL_CAN_STATE_UNINIT = 0,
    HAL_CAN_STATE_STOPPED,
    HAL_CAN_STATE_STARTED,
    HAL_CAN_STATE_SLEEP,
    HAL_CAN_STATE_ERROR
} hal_can_state_t;

typedef enum {
    HAL_CAN_BUS_ERROR_ACTIVE = 0,
    HAL_CAN_BUS_ERROR_PASSIVE,
    HAL_CAN_BUS_OFF,
    HAL_CAN_BUS_RECOVERING,
    HAL_CAN_BUS_UNKNOWN
} hal_can_bus_state_t;
```

控制器生命周期与总线错误状态分别管理，不能用 `started` 单一标志描述全部情况。硬件唤醒和恢复中间态可通过状态通知及诊断报告。Stopped 时总线状态可能未知，不能假设为 Error Active。Sleep 仅表示控制器硬件模式，不表示整个 ECU 睡眠。

## 6. HAL CAN 接口契约

### 6.1 Device Object + Ops

继续使用静态 `hal_can_t` 设备对象及 `hal_can_ops_t`。不同控制器实例持有独立配置、队列、SDK 句柄及统计数据。同一个固件可以链接多个对象，但 HAL 不提供多网络状态机。已有对象内部字段可在维护接口兼容的前提下逐步私有化，不强制立即重构。

```c
hal_status_t hal_can_init(hal_can_t *self);
hal_status_t hal_can_deinit(hal_can_t *self);
hal_status_t hal_can_start(hal_can_t *self);
hal_status_t hal_can_stop(hal_can_t *self);
hal_status_t hal_can_recover(hal_can_t *self);

hal_status_t hal_can_send(hal_can_t *self,
                          const hal_can_frame_t *frame,
                          uint32_t tx_handle);
void hal_can_poll(hal_can_t *self);

hal_can_state_t hal_can_get_state(hal_can_t *self);
hal_can_bus_state_t hal_can_get_bus_state(hal_can_t *self);
void hal_can_get_diag(hal_can_t *self, hal_can_diag_t *diag);
```

初始化配置来源沿用现有对象绑定方式，但必须在 init 前确定，生命周期内保持有效；变更配置需要停机并重新初始化。Init 不启动总线通信。Start 启动硬件通信；Stop 真正停止正常通信并终结未完成 TX，不能只关 NVIC。Deinit 禁止外设中断、清理资源并回到未初始化状态。重复操作语义（幂等或明确错误）应统一记录。对于不能立即完成的硬件操作，使用有界等待或 poll 状态推进，禁止无期限阻塞。

### 6.2 发送与确认

`HAL_OK` 只表示请求已受理，不表示总线发送成功。`HAL_ERR_BUSY` 表示邮箱不可用；`HAL_ERR_NOT_READY` 表示未启动；Bus-Off 返回 `HAL_ERR_CAN_BUS_OFF`。非 HAL_OK 的请求不产生发送确认。

```c
typedef enum {
    HAL_CAN_TX_DONE = 0,
    HAL_CAN_TX_CANCELLED,
    HAL_CAN_TX_FAILED
} hal_can_tx_result_t;

typedef void (*hal_can_tx_callback_t)(uint8_t controller,
                                      uint32_t tx_handle,
                                      hal_can_tx_result_t result);
hal_status_t hal_can_set_tx_callback(hal_can_t *self,
                                     hal_can_tx_callback_t cb);
```

保留 TX Pending Bitmap；每个 TX MB 保存上层传入的 `tx_handle`。HAL 不解释 handle 的 PDU 含义。同一控制器的未完成事务标识不得冲突，CanIf 负责生成与映射；Shell 调试发送也必须采用不会与业务冲突的标识及权限策略。

每个 HAL_OK 请求在成功、硬件失败、Bus-Off 取消、Stop 或 Deinit 时最终恰好通知一次。TX_DONE 必须依据 SDK/硬件定义的实际发送成功条件，不能将 Abort/Cancel 的完成标志当作发送成功。硬件重发或持续无 ACK 时，不能无依据报告成功；应通过显式取消、恢复或超时策略终结请求，具体控制策略归上层。

首版允许 TX 完成轮询，不强制中断。建议在 `poll()` 中统一派发 RX、TX 和状态通知。`send()` 不直接回调上层；如果需要提前采集完成标志，先保存完成记录，再由 poll 派发。槽位仅在完成记录安全保存后才能重用，不得覆盖旧 handle。

完成通知的存储必须有界且不能静默丢失。Stop/Deinit 如果采用异步终结语义，应先排空待派发确认，再宣告停止/反初始化完成；调用者必须继续推进 poll 直到生命周期结束。具体采用同步有界终结或异步状态机，应在实现时明确选择并测试，不混用语义。

### 6.3 接收与状态回调

```c
typedef void (*hal_can_rx_callback_t)(uint8_t controller,
                                      const hal_can_frame_t *frame);
hal_status_t hal_can_set_rx_callback(hal_can_t *self,
                                     hal_can_rx_callback_t cb);

typedef void (*hal_can_state_callback_t)(uint8_t controller,
                                         hal_can_state_t state,
                                         hal_can_bus_state_t bus_state);
hal_status_t hal_can_set_state_callback(hal_can_t *self,
                                        hal_can_state_callback_t cb);
```

保留多个 RX 回调的静态注册方式，重复注册行为明确，注册满返回错误。CanIf 为正式业务消费者；Sniffer 为可选调试消费者。业务接收不可因调试输出阻塞而丢失。回调仅在公共运行上下文执行，帧指针只在回调期间有效；需要延后处理时上层复制数据。首版约束回调不阻塞、不递归调用 poll、不直接改变控制器生命周期，发送请求由 CanIf 后续调度提交。

回调应在正常通信开始前绑定，或明确处理尚未绑定期间的数据；无消费者丢弃与软件队列溢出分别统计。初始化、停止和重新启动是否清理回调必须有统一契约，不能意外丢失正式消费者。

### 6.4 硬件唤醒接口

```c
hal_status_t hal_can_sleep(hal_can_t *self);
hal_status_t hal_can_enable_wakeup(hal_can_t *self, bool enable);
hal_status_t hal_can_check_wakeup(hal_can_t *self, bool *detected);
hal_status_t hal_can_clear_wakeup(hal_can_t *self);
```

这是控制器本身的硬件能力接口，不是网络睡眠或 ECU 低功耗接口。对于需要专用时钟、唤醒中断或外部收发器才能工作的模式，驱动应遵守芯片限制。不支持的能力返回 `HAL_ERR_NOT_SUPPORTED`，不得用普通 Stop 伪装成支持 Wakeup。

当前阶段不要求完成整个 Power 流程，但要完成硬件能力核查，冻结接口边界；实际支持的唤醒路径必须有独立台架验证才可声明完成。

## 7. HAL CAN RX / TX / FIFO 运行设计

```mermaid
flowchart LR
    MB[RX MB] --> ISR[RX ISR]
    FIFO[Hardware RX FIFO] --> ISR
    ISR --> Q[lwrb RX Queue]
    Q --> POLL[hal_can_poll]
    POLL --> IF[CanIf]
    POLL --> DBG[Optional Sniffer]
    IF --> TX[hal_can_send]
    TX --> SLOT[TX MB + Pending Bitmap + Handle]
    SLOT --> POLL
```

### 7.1 RX 路径

ISR 读取硬件、记录原始时间、将完整帧入队并统计异常，不执行 PDU 路由、UDS、Shell 输出等业务。MB 和 FIFO 复用同一帧格式和入队逻辑。硬件 FIFO 用于缓冲中断响应延迟，软件队列用于解耦 ISR 和协议处理，职责不同。

保留每轮 RX 处理预算（现有 CAN0 为 8 帧）；根据持续负载、调度周期和处理成本验证预算，而非固定照搬。队列满时丢弃新帧并计数；不让生产者移动消费者读指针。队列必须保持整帧入队/出队。若 backlog 尚未处理完，Runtime 不应无条件进入长时间等待。

多个邮箱组 IRQ 或 FIFO IRQ 写同一队列时，必须保证生产者串行化；可采用同一抢占优先级、独立队列或短同步区，具体方案需验证。不得仅凭 volatile 或 lwrb 的 atomic 指针声称多生产者安全。ISR 本身也应有界，避免全量扫描及无限排空导致其他中断饥饿。

FIFO 内通常保持接收顺序，但不同 MB、不同 FIFO 或不同 ISR 之间的回调顺序不等于总线到达顺序。若 ISO-TP 等协议依赖同连接帧顺序，应使相关流量走同一有序接收路径，或提供经验证的排序方案。普通 ISR 读取自由运行计数器得到的是采集时间，不是精确线上到达时刻。

### 7.2 CVM0146 FIFO 核查项

现有仓库已在 bench.md 中列出 `flexcan_tx_rx_mb`、`flexcan_tx_mb_rx_enhanceFF`、`flexcan_busoff` 厂商示例，当前 CAN0 配置明确禁用了 Enhanced FIFO。因此应优先阅读厂商实际 SDK，而不是根据 NXP 同类硬件直接推定 CVM0146 参数。

需核查：每个控制器是否支持经典 CAN FIFO；Legacy/Enhanced 类型；过滤表支持的 ID/mask/帧类型；FIFO 深度/水位/溢出；MB 与 FIFO 是否可并行；匹配优先级；共享消息 RAM 分配；中断与清标志顺序；初始化和停止时的 FIFO 清理。资源数值未确认前不写死。

### 7.3 TX 路径

HAL 只选择可用硬件 TX MB 并提交；不持有逻辑 PDU 软件队列，不决定诊断/业务报文优先级。CanIf 按需要缓存、重试与选择逻辑报文；硬件实际仲裁仍由 CAN 控制器及总线决定。若需要为诊断保留物理发送资源，应通过明确的硬件资源配置和 CanIf 选择规则共同实现，而不是在 HAL 内按诊断 CAN ID 判断。

### 7.4 诊断与可观测性

保留现有统计并明确口径，至少区分：RX MB/FIFO 接收、MB Overrun、FIFO Overrun、软件队列 Drop、无消费者丢弃、队列峰值、TX Accepted、TX Done、TX Busy、TX Cancel、TX Failed、Bus-Off 次数和恢复失败。硬件无法精确计数时标注为事件次数或不支持，不能声称是精确丢帧数量。

通用统计和芯片专用寄存器快照分离。现有 `hal_can_get_regs()` 和 Shell 寄存器命令可以保留为平台调试扩展，但 CanIf 不依赖这些 FlexCAN 专属寄存器。

## 8. 多控制器、CanIf、CanSM、CanNm 与收发器

### 8.1 多控制器边界

HAL CAN 能实例化 CAN0/CAN1/CAN2 等硬件对象，但只操作传入的 `self`。跨网络的初始化顺序、启停、通信模式、恢复协调归 CanSM；统一 poll 由 Project/Runtime 调度；逻辑发送及 PDU 路由归 CanIf。

| 当前辅助接口 | 最终归属 |
| --- | --- |
| `hal_can_start_all/stop_all` | CanSM 或项目初始化阶段协调 |
| `hal_can_poll_all` | Project/Runtime 调度 |
| `hal_can_soft_reset_all` | ECU Manager / Boot 交接 |
| `hal_can_start_ch/stop_ch` | CanSM 通过 CanIf 操作 |
| `hal_can_send_ch` | CanIf 或受限的台架调试入口 |
| `hal_can_get_ch*` | 静态板级注册/CanIf 硬件映射/调试查询 |

在 CanIf/CanSM 尚未实现时保留现有辅助接口用于 EVB 验证，不为目录纯洁性删除可运行功能。新业务不得将这些辅助接口当成跨网络管理 API。

### 8.2 HAL CANTRCV

独立支持 TJA104x 等收发器，通过 Device Object + Ops 或器件适配实现不同控制能力。板级配置负责绑定 EN/STB、唤醒引脚及可用模式。

```c
typedef enum {
    HAL_CANTRCV_NORMAL = 0,
    HAL_CANTRCV_STANDBY,
    HAL_CANTRCV_SLEEP
} hal_cantrcv_mode_t;

hal_status_t hal_cantrcv_init(hal_cantrcv_t *self);
hal_status_t hal_cantrcv_set_mode(hal_cantrcv_t *self,
                                 hal_cantrcv_mode_t mode);
hal_status_t hal_cantrcv_get_mode(hal_cantrcv_t *self,
                                 hal_cantrcv_mode_t *mode);
hal_status_t hal_cantrcv_enable_wakeup(hal_cantrcv_t *self, bool enable);
hal_status_t hal_cantrcv_check_wakeup(hal_cantrcv_t *self, bool *detected);
hal_status_t hal_cantrcv_clear_wakeup(hal_cantrcv_t *self);
```

部分收发器只具有 Normal/Standby 或无法读取独立硬件唤醒标志，返回不支持，不虚构功能。单个收发器的模式执行归 HAL CANTRCV，多个网络协调不归它。外置 SBC 的其他功能仍由相应驱动负责。

### 8.3 CanIf

首版使用静态配置，不引入独立 PduR；按逻辑网络/控制器、CAN ID、STD/EXT、mask 进行路由。配置定义 Rx PDU、Tx PDU、接收目标和发送确认目标。重复或重叠路由必须明确单播/多播及优先级，不依赖表的偶然顺序。

CanIf 将上层 PDU ID 映射至硬件实例及 CAN 帧，把 HAL TX handle 映射回上层事务。上层收到发送受理、完成、失败/取消等明确结果。CanIf 可实现必要的 TX 缓冲及重试，管理 PDU Online/Offline/RX-only 等通信模式，并将状态/唤醒通知转给 CanSM 或 Power Manager。

```text
DBC_Comm ──┐
ISO-TP  ───┼── CanIf ── HAL CAN
CanNm   ───┘      └── HAL CANTRCV（控制及状态接口）
```

DBC_Comm 管理周期、错相与信号有效性；ISO-TP 管理流控和分段时序；CanNm 管理 NM 报文。CanIf 不再重复这些功能。

### 8.4 CanSM

每个逻辑网络拥有独立的通信状态机，基础状态可采用 NO_COMMUNICATION、SILENT_COMMUNICATION、FULL_COMMUNICATION、BUS_OFF_RECOVERY。项目配置描述逻辑网络到控制器/收发器映射，优先由 CanIf 持有硬件对象，CanSM 使用逻辑网络 ID。

**Bus-Off 策略所有者最终为 CanSM。** HAL 检测、记录、执行硬件 Freeze/Halt/恢复步骤并报告结果；CanSM 决定恢复间隔、次数、快速/慢速策略与通信降级。若硬件需要软件控制自动恢复，应明确配置；禁止 HAL 自行恢复与 CanSM 重试同时发生。当前 EVB 可以由显式台架策略发起恢复，但不能将其永久固化为 HAL 的业务策略。

恢复过程应有期限，硬件等待超限报告错误；恢复期间拒绝新 TX，所有已受理但未完成的 TX 产生明确终态通知。

### 8.5 CanNm

作为独立 Stack，负责网络请求/释放、NM 报文收发、网络保持、Prepare Bus Sleep / Bus Sleep 等协议状态及主动/被动网络唤醒。CanNm 通过 CanIf 收发，不操作 GPIO、MCU 低功耗寄存器或收发器。

不是所有 CAN 网络都必须运行 CanNm。例如诊断网络可没有 NM 协议，仍允许通过硬件唤醒及产品策略进入通信。NM 具体状态机、报文格式、超时及是否采用 AUTOSAR 风格参数在模块开发时依据产品协议确定，本文不提前虚构参数。

## 9. Power Manager 与 HAL Power

### 9.1 两层电源管理

```mermaid
flowchart TB
    APP[车辆状态 / KL15 / 业务请求] --> PM[Power Manager]
    PM <--> NM[CanNm]
    PM <--> SM[CanSM]
    PM <--> NVM[NvM / I/O / Health]
    PM --> RT[Runtime 低功耗交接]
    RT --> HP[HAL Power]
    HP --> MCU[MCU 电源 / 时钟 / 唤醒硬件]
    SM --> IF[CanIf]
    IF --> CAN[HAL CAN]
    IF --> TRCV[HAL CANTRCV]
```

Power Manager 是整机策略层：休眠条件、模块协调、休眠仲裁、唤醒源验证、恢复流程、取消休眠。HAL Power 是 MCU 物理低功耗执行层：配置低功耗模式、唤醒硬件、读取及清除标志、RAM 保持、时钟恢复。HAL CPU 只提供 WFI 等 CPU 原语，Runtime 管理普通空闲等待及与 RTOS 的交接。普通 WFI/RTOS Idle 不等于整机深度休眠。

### 9.2 HAL Power 接口候选

```c
typedef enum {
    HAL_POWER_RUN = 0,
    HAL_POWER_SLEEP,
    HAL_POWER_STOP,
    HAL_POWER_STANDBY
} hal_power_mode_t;

hal_status_t hal_power_init(void);
hal_status_t hal_power_enter(hal_power_mode_t mode);
hal_status_t hal_power_get_mode(hal_power_mode_t *mode);
hal_status_t hal_power_enable_wakeup(hal_wakeup_source_t source);
hal_status_t hal_power_disable_wakeup(hal_wakeup_source_t source);
uint32_t hal_power_get_wakeup_flags(void);
hal_status_t hal_power_clear_wakeup_flags(uint32_t flags);
```

模式枚举是抽象语义，并非 CVM0146 已证实支持的全部模式。具体映射、唤醒源标识、RAM 保持、时钟恢复与复位行为必须结合 SDK、手册和实际板级电路确定。对于不支持的模式返回 NOT_SUPPORTED。深度休眠可能经复位恢复，不能假设 `hal_power_enter()` 总会原地返回；启动代码应保留并报告复位/唤醒原因，避免过早清除硬件证据。

HAL Power 不调用 CanNm、CanSM、NvM 或业务模块，不判断 KL15，不直接设置应用输出或外部收发器模式。外部 LDO/SBC 电源策略由上层和器件驱动协调。

### 9.3 Power Manager 状态机

```mermaid
stateDiagram-v2
    [*] --> STARTUP
    STARTUP --> RUN
    RUN --> PRE_SLEEP: 所有运行请求释放
    PRE_SLEEP --> RUN: 新请求或准备失败
    PRE_SLEEP --> SLEEP: 所有条件满足并安全交接
    SLEEP --> WAKEUP: 硬件唤醒
    WAKEUP --> RUN: 恢复并验证成功
    WAKEUP --> PRE_SLEEP: 无有效运行请求且允许再睡
```

首版采用静态运行请求位图，每个独立请求者拥有固定 bit；申请/释放采用幂等语义。多个请求者不可共用一个 bit，否则一个请求者释放可能错误清除其他请求。并发更新须有明确所有权或同步。无请求仅表示允许启动休眠准备，不代表可以立即进入低功耗。

```c
void power_request_run(power_user_t user);
void power_release_run(power_user_t user);
void power_manager_run(time_ms_t now);
```

运行请求来源包括应用、诊断、NvM、I/O、通信网络及按配置启用的调试模块。网络请求与电源请求需区分，避免 CanNm 等待 Power 释放而 Power 又等待 CanNm 休眠形成循环等待。网络状态和本地业务请求分别参与休眠准备与最终仲裁。

### 9.4 ECU 休眠顺序（逻辑示意）

1. 应用释放网络及 ECU 运行请求；Power Manager 开始休眠准备。
2. 配置了 NM 的网络由 CanNm 完成网络休眠协商；未配置 NM 的网络按自身策略处理。
3. CanSM 协调 CanIf 关闭普通 PDU 发送/接收，按协议阶段保留必要路径，完成控制器和收发器状态切换。
4. 等待 NvM 写入完成、输出达到产品定义的安全状态、看门狗及其他外设完成低功耗准备。
5. 配置硬件唤醒源、保留必要的唤醒标志；若出现新运行请求、待处理唤醒或准备超时，则取消休眠并回滚。
6. Runtime 与 HAL Power 完成最终原子性检查和低功耗交接。裸机与 FreeRTOS 分别采用符合自身机制的方式，禁止未经协调在 RTOS 任务中直接进入破坏调度时基的深度休眠。

### 9.5 CAN 被动唤醒顺序（逻辑示意）

```mermaid
sequenceDiagram
    participant BUS as CAN Bus
    participant HW as Controller / Transceiver
    participant HP as HAL Power
    participant PM as Power Manager
    participant SM as CanSM / CanIf
    participant NM as CanNm
    BUS->>HW: 总线活动
    HW->>HP: MCU硬件唤醒事件
    HP->>PM: 硬件原因/恢复通知
    PM->>SM: 请求恢复必要通信路径
    SM->>HW: 恢复控制器/收发器
    SM->>NM: 恢复网络处理（若配置NM）
    NM->>PM: 网络状态/有效唤醒信息
    PM->>PM: 验证并恢复业务或重新休眠
```

物理路径可能来自 CAN 控制器、CAN 收发器外部唤醒引脚或 SBC，取决于 PCB 与 MCU 模式。CanNm 不是深度睡眠中的硬件检测器；它负责 MCU 恢复运行后的网络唤醒语义。若有效唤醒需要接收 NM 报文，则必须先开放必要的 CAN 接收路径，再完成协议级验证。无 NM 网络不强制走 CanNm。

## 10. 公共时基、Runtime 与并发规则

### 10.1 权威时间与调度节拍分离

旧版 SysTick 累加方案不再作为 ECU 权威时间基线。裸机与 FreeRTOS 应共享独立的自由运行硬件计数器语义（CVM0146 优先评估恢复早期 LPIT 实现），SysTick/FreeRTOS Tick 仅用于任务调度及普通空闲唤醒。Host 提供确定性虚拟计数器。

```c
/* HAL：名称可与现有时钟树模块区分，建议独立 monotonic/timer 接口 */
uint32_t hal_clock_raw(void);
uint32_t hal_clock_frequency(void);

/* Core */
typedef uint32_t time_ms_t;
void time_init(void);
void time_update(void);
time_ms_t time_now_ms(void);
```

HAL 提供无副作用的统一方向原始计数，明确频率、位宽、计数方向和运行模式；Core 在单一 Runtime 上下文计算差值、毫秒换算及余数累积。`time_now_ms()` 为公共时间快照；ISR 仅采集原始计数，不修改 Core 累积状态。所有公共毫秒时间接口统一使用 `time_ms_t`，原始计数使用 `uint32_t` 或明确的 raw 类型，不混用时间单位。

独立计数器只有在其时钟持续运行、两次采样之间未跨越完整计数周期且频率稳定时，才能补算中断屏蔽期间真实经过时间。根据实际频率计算最大采样间隔，并约束队列事件最大保留时间、转换锚点和回绕；对未知跨越多次回绕或时钟停止的情况不可声称可恢复。深度休眠采用后续 Power 定义的低功耗时钟补偿或明确重建时间轴、清理相关协议状态。

`periodic_take()` 应明确非零周期、最大允许跨度、异常返回及重同步策略。无符号差值在有效跨度内支持回绕；超过上限报告范围错误，而非试图无条件判断真实倒序。跨度按任务需求确定，不统一固定为 10 倍周期。时间异常不能污染上次有效调度基准。毫秒绝对时间比较须遵守半周期范围约束。

验收必须包含独立参考时间对比、短期屏蔽中断、原始计数与毫秒回绕、余数累计、跨度超限及 Flash 操作影响，不能仅测试单调性。CVM0146 Flash 操作是否阻塞执行及 LPIT 是否持续计数仍需实测。

### 10.2 运行后端

保留简单公共 `runtime_run(step)` 和 `ecu_run_once(now)` 模型：裸机主循环、FreeRTOS 静态 Runtime Task、Host 确定性虚拟执行。首版采用一个公共上下文推进 CAN/CanIf/协议和应用；需要真正独立的硬实时任务时再扩展。不建设完整 OSAL。

Ports 不引用具体 SoC 私有头文件，使用 HAL CPU、公开 Runtime 契约等链接期绑定接口。等待/事件通知需避免 check-then-sleep 丢唤醒；FreeRTOS FromISR 调用必须满足中断优先级配置。当前 EVB 已记录启用 WFI 会导致 CAN RX 不可靠，因此保留禁用 WFI 的现有配置，问题定位及验证通过前不强制打开。

### 10.3 临界区与缓冲区

当前 IRQ 临界区使用全局嵌套深度，退出时无条件恢复中断使能，需修正为保存并恢复原始屏蔽状态的语义（可通过厂商接口或 Cortex-M 平台原语实现），并明确 ISR/task 使用范围。不能因退出 HAL 临界区而意外打开外部已关闭的中断。

CAN/UART 环形缓冲区遵循生产者/消费者所有权。UART 当前满时 ISR 调用 `lwrb_skip()`，与正常消费者共享读指针；优先改成丢弃新字节并计数，或证明相应同步正确。UART TX/Shell 阻塞输出应逐步改为有界或异步方式，避免 CAN poll 被长时间阻塞。

### 10.4 Host 的验证边界

Host 是正式目标，使用同一公共接口及业务代码，提供虚拟 GPIO、CAN、时钟、Flash 等。单线程确定性仿真可验证协议、超时、回绕、队列满、状态机和错误注入；可在指定检查点注入模拟 ISR 事件，验证部分逻辑交错。它不能证明真实 Cortex-M 中断抢占、内存顺序、WFI、硬件唤醒和 Flash 阻塞正确性，必须另用并发测试和 EVB/HIL 证据验证，不得用 Host PASS 替代。

## 11. 其他 HAL 设计共识

| 项目 | 最终决策 |
| --- | --- |
| GPIO 静态注册、Linker Section、Handle/Ops | 保留 |
| 单引脚配置失败 | 保留 ops=NULL 占位、局部降级；框架级失败和资源超限明确报告 |
| GPIO 可观测性 | 增加 `hal_gpio_status()`（total/ready/failed）及单引脚 `hal_gpio_is_ready()`；Board/ECU Manager 决定关键引脚失败策略 |
| GPIO Toggle | 保留硬件原子翻转与读写退化；明确退化路径非原子、只读后端不支持；不为此引入复杂锁 |
| GPIO 安全状态 | 无效后端软件 no-op 不等于物理输出安全；初始化毛刺、关键输出状态需单独验证 |
| 外部 GPIO/MUX | 保留后端扩展能力；共享地址线、扫描缓存、I²C 失败、ISR 访问限制由驱动/服务处理 |
| Shell | 命令与 HAL 模块共同维护；核心驱动不依赖命令；Kconfig 可独立裁剪调试功能 |
| 私有细节 | GPIO 链接段边界重复定义可提取私有头文件；不为移动 Shell 命令扩大公共接口 |
| RAM | 按实际实例、配置容量和 map 文件预算，避免固定大缓存不受控扩张 |

## 12. 当前源码与定版差距

以下是对参考提交 `7a62f78...` 的静态审查结论，不代表此后提交的状态；开发前重新核对工作树。

| 现状 | 定版处理 |
| --- | --- |
| `hal_can0_cvm014x.c` 已有 MB RX、lwrb、8帧 poll 预算 | 保留，增加 FIFO 路径、时间戳、硬件/软件溢出统计 |
| `fifo_enable=true` 返回 NOT_SUPPORTED | 改为明确 RX mode 和真实硬件 FIFO 实现 |
| `can_build_mb_cfg()` 静默限制邮箱数量 | 改为初始化前合法性检查与资源拒绝 |
| 底层 `FlexCanDrv_Configure()` 结果被忽略 | 核对 SDK 返回语义；检测配置失败或按实际接口执行回读验证 |
| `can_stop()` 只关闭 IRQ、清 started | 核实并实现真实硬件停止及请求终结 |
| TX Bitmap 与完成计数已存在 | 保留，增加 handle 与逐请求确认；确认成功和取消区别 |
| 当前 TX 完成为轮询，提交说明曾表述为中断 | 统一文档和实际行为；轮询本身可保留 |
| Bus-Off 已有 Freeze/Wait Bus 状态机 | 保留硬件机制，增加期限，将策略所有权交给 CanSM |
| 多组 IRQ 扫描全部 RX MB | 核对抢占优先级与生产者串行化，避免重复收集/竞争 |
| RX 回调注册满后无反馈 | 返回状态，记录正式消费者与调试消费者的边界 |
| `hal_can_start_all()` 等辅助函数 | 保留 EVB 兼容，后续移交相应模块，不扩展成 HAL 管理框架 |
| HAL CAN 命令已用 `hal_can_get_ch*()` 查询配置 | 保留；限制正常业务期间绕过 CanIf 的写操作 |
| 当前权威时间使用 `hal_systick_ms()` | 恢复独立计数器；SysTick 仅调度/唤醒 |
| 当前裸机 EVB 已有经典 CAN 基础收发记录 | 不等于 FIFO、FreeRTOS 或多实例已经验证 |

参考源码：

- [HAL CAN 公共接口](https://github.com/binbinqb/guiyuan-ecu/blob/7a62f78e33f86c4fc61bffa5095a023fada27d34/hal/include/hal_can.h)
- [CAN0 平台驱动](https://github.com/binbinqb/guiyuan-ecu/blob/7a62f78e33f86c4fc61bffa5095a023fada27d34/hal/can/hal_can0_cvm014x.c)
- [CAN 公共辅助接口](https://github.com/binbinqb/guiyuan-ecu/blob/7a62f78e33f86c4fc61bffa5095a023fada27d34/hal/can/hal_can.c)
- [IRQ 平台实现](https://github.com/binbinqb/guiyuan-ecu/blob/7a62f78e33f86c4fc61bffa5095a023fada27d34/hal/irq/hal_irq_cvm014x.c)
- [台架记录](https://github.com/binbinqb/guiyuan-ecu/blob/7a62f78e33f86c4fc61bffa5095a023fada27d34/docs/bench.md)

## 13. HAL CAN V1.0 实施顺序与验收

原则：先冻结契约，再实现和测试；不要求等到 CanSM/CanNm/Power 全部实现才能定版。可以用最小台架回调和策略模拟器验证 HAL 接口，正式模块后续接入。下表均为待验收，不虚报完成。

| 编号 | 工作内容及验收条件 | 主要验证目标 |
| --- | --- | --- |
| CAN-01 | 固定 Classic CAN 数据结构、过滤语义、返回值；禁止 FD 分支 | Host + Target build |
| CAN-02 | 无效模式、过滤表、ID/mask、邮箱/RAM 超限明确拒绝，不静默截断 | Host + EVB |
| CAN-03 | Init/Start/Stop/Deinit 生命周期和失败状态一致；停止后无继续正常发送 | EVB |
| CAN-04 | 修复临界区原始状态恢复；验证 ISR 与消费者共享队列安全 | 并发测试 + EVB |
| CAN-05 | MB 标准/扩展帧、0~8字节、精确/掩码/全收过滤 | EVB + Kvaser |
| CAN-06 | FIFO 标准/扩展帧、过滤、水位、满溢、连续接收顺序 | EVB + Kvaser |
| CAN-07 | 混合模式若支持，验证 MB/FIFO 匹配优先级、RAM 分配、无重复或异常乱序 | EVB + Kvaser |
| CAN-08 | 软件队列满、预算限制、无消费者、统计口径、回调注册满 | Host + EVB |
| CAN-09 | TX BUSY、多个 MB、同 ID 不同 handle、正常/失败/取消逐请求确认恰好一次 | Host + EVB |
| CAN-10 | Bus-Off 检测、拒绝新 TX、待发取消、显式恢复、恢复超时与失败通知 | Host + EVB |
| CAN-11 | 原始接收时间戳、计数回绕、长队列等待和转换边界 | Host + EVB |
| CAN-12 | 硬件 Sleep/Wakeup 能力核查，受支持的控制器唤醒行为独立验证 | EVB；不支持项明确标注 |
| CAN-13 | Shell 状态、统计、寄存器命令；禁用命令后的构建；Sniffer 不拖慢业务 | Host build + EVB |
| CAN-14 | BareMetal / FreeRTOS 同接口构建及真实收发，Host 同接口行为测试 | 三运行目标 |
| CAN-15 | 记录 Flash/RAM/map、最大 ISR/poll 耗时、总线负载与丢帧；按实例预算 | EVB + build |
| CAN-16 | 另一硬件实例（若有可用台架）验证对象状态独立；无台架时标注未验证实例 | EVB 或明确延期 |

硬件 FIFO 是 V1.0 正式功能，不能用 Host 模拟通过替代实际硬件验收。若厂商资料证明某实例不支持 FIFO 或混合模式，按能力边界标注，而不是声称已实现。经典 CAN、MB 和 FIFO 的目标支持范围必须与发布说明一致。

建议台架使用 Kvaser，经典 CAN 500 kbit/s 为首轮测试基线，不将其固定为 HAL 唯一波特率。测试覆盖常态负载、突发、长阻塞、无 ACK、重复启停及故障恢复；通过独立测量确认总线收发、发送确认及时间准确性。缓存容量、poll 预算和恢复期限必须基于实测结果与产品需求冻结。

## 14. 后续模块开发路线

| 阶段 | 交付目标 |
| --- | --- |
| R0 | 公共时基/IRQ 契约修正；HAL CAN V1.0 接口收敛 |
| R1 | HAL CAN MB/FIFO、TX confirmation、Bus-Off、三运行目标验收；冻结 HAL CAN V1.0 |
| R2 | CanIf 静态 PDU 路由、发送确认、通信控制；接入 DBC_Comm 与 ISO-TP |
| R3 | HAL CANTRCV、CanSM、多个逻辑网络管理与 Bus-Off 策略 |
| R4 | CanNm，按网络协议实现 NM 和网络休眠/唤醒 |
| R5 | HAL Power、Power Manager、整机休眠与唤醒闭环，验证实际静态电流及唤醒延迟 |
| R6 | BCM 业务及 I/O、NvM、Health 等服务持续集成与 PC-SIL/HIL 回归 |

路线允许独立模块并行推进；例如 ISO-TP/UDS 或 GPIO/ADC 不需要等待整机 Power 完成。阶段是交付依赖建议，而非要求提前生成所有模块。

## 15. 给 Codex 的执行约束与完成报告

- 先读现有源码、AGENTS.md、构建脚本、厂商 SDK 示例及本规范；不能直接以示例接口替换全部已工作的代码。
- 首次修改仅围绕 HAL CAN V1.0 与直接依赖（Time、IRQ、队列及台架）；不要顺手重写 GPIO、UART、Shell 或实现未来 CanSM/CanNm/Power 空模块。
- 保持现有对象化、静态配置和调试模式；必要接口调整一次性同步 HAL 实现、board cfg、命令、项目与测试。
- 禁止静默回退、截断或吞掉初始化失败；产品级降级必须可观测，不能混同于无声失败。
- 禁止在 HAL 内加入逻辑 PDU、网络管理、诊断业务、CAN FD 兼容分支或整机电源策略。
- 每次提交列出改动文件、行为变更、已执行命令、编译与测试结果、RAM/Flash 变化以及尚未验证的项目。
- 对实际无法获得的 SDK、EVB、Kvaser、硬件唤醒或其他测试条件明确标注 BLOCKED/NOT RUN，不声称已通过。

发布条件：接口契约冻结、约定的功能实现、适用的验收项具有证据；未验证的控制器或可选硬件能力明确列出。API 冻结不等于硬件驱动已经量产验证，后续允许缺陷修复，但不得无版本说明改变已冻结语义。

## 16. 总结

归元 ECU 不需要复制完整 AUTOSAR，而应保持清晰、轻量、可验证的汽车 ECU 软件层次：

> HAL CAN 驱动一个控制器；HAL CANTRCV 驱动一个收发器；CanIf 管报文；CanSM 管通信状态及多个网络协调；CanNm 管网络协议状态；Power Manager 管整机电源策略；HAL Power 管 MCU 物理低功耗；Runtime 管执行与等待。

本文基于对话和此前静态源码审查整理，不包含新的仓库修改、编译、硬件测试或厂商资料核实结果。FIFO 容量、共享 RAM、唤醒能力、Flash/时钟行为等仍以 CVM0146 实际 SDK、参考手册及台架结果为准。
