# 归元 ECU — HAL V1.0 总体定版规范与实施索引

版本：V1.0 设计基线（2026-12-02） | 目标：CVM0146 / BareMetal / FreeRTOS / Host PC-SIL

**状态：设计规范，不是代码发布或硬件验收报告。** 代码基线为 [b09c30a](https://github.com/binbinqb/guiyuan-ecu/tree/b09c30af4ce0e3571931bc210acfa6ee87da3254)。原有四份文档按原样归档；本文明确后续决策的优先级。新增各模块接口为待实施的统一契约，而非已经存在的符号。未看到其他已勾选任务的独立设计文件，故本包提供补充设计基线，不声称覆盖未知旧稿。

**CVM0146 裸机项目决策（2026-12-03）**：当前工程统一以 SysTick 为系统时基，默认节拍为 1 ms，覆盖本文及分册中的独立计数器要求。Runtime、CAN 时间戳和毫秒超时共用该计数。实现及中断屏蔽期间的计时限制见 [裸机时基说明](../baremetal-timebase.md)。

## 1. 冻结范围与阅读顺序

| 文档 | 覆盖范围 | 来源/状态 |
|---|---|---|
| [总体架构](Guiyuan_ECU_V1.0_Architecture.md) | 分层、Runtime、Services | 原稿；时间与本版冲突以本文为准 |
| [MCU System HAL](Guiyuan_ECU_MCU_System_HAL_Design_V1.0.md) | Clock、CMU、Reset、Power、CPU、IRQ、WDG、Timer、RTC、SysTick、Flash、条件性 FCCU/ECC | 原稿；本文统一接口 |
| [CAN 与 Power](Guiyuan_ECU_CAN_Power_Design_V1.0.md) | Classic CAN、MB/FIFO、CanIf/CanSM/CanNm、Power | 原稿 |
| [GPIO](Guiyuan_ECU_HAL_GPIO_Design_V1.0.md) | 片内 GPIO、PCA9555/TCA9539、Host | 原稿 |
| [I2C](01_HAL_I2C_V1.0.md) | 主机事务、重复 START、总线恢复 | 新增 |
| [SPI](02_HAL_SPI_V1.0.md) | 总线与设备、CS、IRQ/DMA | 新增 |
| [UART](03_HAL_UART_V1.0.md) | 字节流、IRQ/DMA、Shell | 新增 |
| [ADC](04_HAL_ADC_V1.0.md) | 物理通道、扫描、触发、DMA | 新增 |
| [Timer 与 PWM](05_HAL_Timer_PWM_V1.0.md) | 自由计数、周期、捕获、PWM | 新增 |
| [CANTRCV](06_HAL_CANTRCV_V1.0.md) | 模式、唤醒、后端 | 新增 |
| [CRC](07_HAL_CRC_V1.0.md) | CRC 参数、软硬件一致性 | 新增 |
| [Flash 补充](08_HAL_Flash_V1.0.md) | 读擦写、区域、RWW、复位 | 新增，补足 System HAL 原稿 |

V1.0 不做 CAN FD/CanFdIf、LIN/LINTRCV、USB、Ethernet、独立公共 DMA/PDB/ICU/PinMux，也不为 DAC、CMP、RNG 等未确认需求创建空模块。FCCU、RTC、ECC 的独立功能以硬件证据为准，不凭复位枚举推断支持能力。Shell 和 lwrb 保持现有组织，不是外设硬件能力。

## 2. 依赖及所有权

```mermaid
graph TD
    App[Application / Services] --> IF[CanIf / CanSM / IoHwAb / NvM]
    IF --> P[Peripheral HAL]
    IF --> PM[Power Manager]
    PM --> HP[HAL Power]
    P --> SYS[Clock / IRQ / Reset / Timebase]
    HP --> SYS
    HP --> CMU[CMU / WDG / RTC / CPU]
    P --> SDK[Platform SDK]
    SYS --> SDK
    CMU --> SYS
    P --> DM[Private DMA / trigger resources]
    DM --> SDK
```

Board 维护静态资源表并组织初始化；Power Manager 负责业务休眠准入；HAL Power 负责 MCU 硬件电源切换；低层模块不得反向依赖上层。CANTRCV 不进入 MCU HAL Power 内部；CanSM/CanIf 协调收发器和控制器，CanNm 管理网络协议。RS2260 是独立 MUX 器件驱动，IoHwAb 组织扫描和信号解释，不作为 GPIO 或 ADC 后端。PCA9555/TCA9539 通过 GPIO adapter 使用 I2C；高低边、RF、外置 EEPROM/Flash 为器件驱动。

## 3. 公共契约（冲突时优先）

- 保留 `hal_comm.h` 的 `hal_status_t`、`hal_obj_t` 及既有错误码，不重新发明公共状态枚举。`HAL_OK` 必须对应接口声明的完成/受理语义；错误不得被布尔化或忽略。`HAL_ERR_BUSY` 表示资源已被占用，`HAL_ERR_NOT_READY` 表示状态不允许，`HAL_ERR_NO_DATA` 表示没有新数据，`HAL_ERR_NOT_SUPPORTED` 表示真实能力不具备。可恢复和不可恢复错误由模块说明，不根据单一通用错误码决定复位。
- 静态配置、静态存储；外设对象独立，统一 `hal_xxx_t *self`。需要多型号后端时使用 Ops + Context；单实例 Clock/Reset/Power 无需强制 Ops。平台实现按编译目标选择；仅公开实际存在的实例。公共入口检查空指针、合法 ID、状态、长度及能力；不要在公共头文件泄露 SDK 类型。避免通用设备基类和复杂动态注册。
- 正常运行前完成资源验证。初始化同一配置重复调用幂等（保留现有明确的 ALREADY_INIT 兼容期亦可，迁移记录）；变更配置必须在停止、无在途事务的受控状态。Stop 不等于清故障，不等于关共享时钟；Reset 仅执行硬件复位，调用者恢复软件状态。不得无界等待。
- 所有毫秒使用唯一 `time_ms_t` 定义（uint32_t，来自 core 的公共时间类型头）；`TIME_MAX_SPAN_MS <= 0x7FFFFFFF`。系统权威时间来自独占自由运行硬件计数器；SysTick/OS Tick 只负责调度。同步事务超时用实时 raw 差值累积/经验证的实时单调读取，不能等待当前调用线程自己的 `time_update()`，也不能用空循环次数假装毫秒。每次采样间隔严格小于完整 raw 回绕期；时钟变更时禁止在途事务；sleep epoch 不跨域直接相减。启动时使用有界、经验证的启动等待；不得依赖未运行的 OS。
- ISR 只处理硬件事件、短小锁存、搬运必要数据；除 GPIO/CMU 等明确声明 ISR 回调的模块外，通信异步完成和 ADC 批次通知统一在 `poll()` 的主循环/Runtime task 上下文。禁止阻塞、递归 poll 和生命周期重入。回调指针与数据寿命明确。RTOS FromISR 仅在允许的 IRQ 优先级使用。`hal_irq_save/restore` 只保护极短共享元数据，不替代任务 mutex，也不跨 I2C/SPI/DMA 等待。
- V1.0 以单一 Runtime 调用者为默认；多个任务访问同一总线必须经任务级串行化（OS Port 或明确的单所有者服务）。异步受理后直到完成/取消通知交付之前，调用者保持缓冲区；取消完成必须证明 DMA/外设不再访问内存。完成恰好一次，不因 stop/reset 超时丢失。同步接口返回时硬件不再引用调用者缓冲区；否则不能安全返回，进入可证明的强制停止/系统安全路径。
- HAL DMA 不存在：DMA/DMAMUX/PDB/触发路由由外设后端内部使用，公共控制器由平台唯一初始化，禁止单个外设复位共享 DMA。静态 cfg 表校验通道、请求源、IRQ、定时器计数基准、引脚复用、时钟门控、唤醒资源冲突。按 SDK 确认可访问 RAM、对齐、缓存一致性、内存屏障和 DMA 停止次序。不可用则返回 NOT_SUPPORTED 或显式选择经验证的 IRQ/轮询配置，不在运行中暗中改语义。
- 所有上层写输出必须区分受理、锁存完成、真实物理状态；读数据区分有效、新鲜、快照、过期。错误/掉电不返回伪造成功。Shell 默认只读，写入、复位、故障清除仅受控 EVB 调试并检查所有权。

## 4. 板级资源清单模板（实施前必须填实）

| 资源 | 所有者 | 实例/通道 | 时钟/IRQ | 低功耗行为 | 验证证据 |
|---|---|---|---|---|---|
| 权威计数器 | Core Time | 待 SDK 核查 | 待核查 | 停止/保持/epoch | 原始计数/回绕测试 |
| UART Shell | HAL UART | UART2（现有 EVB） | cfg_clock/cfg_irq | drain 或取消 | 实测波特率 |
| CAN BODY | HAL CAN | CAN0（现有 EVB） | APB/各 IRQ 待核 | MB/FIFO/wakeup | CAN 台架 |
| CAN0 STB | HAL CANTRCV | 当前板 PTC1，型号待 BOM | GPIO | 休眠保持/唤醒 | 原理图与波形 |
| ADC0/1、PDB | HAL ADC | 待定 | cfg | 停采/恢复 | 触发/采样验证 |
| PWM/捕获 | PWM/Timer | 待定 | cfg | 安全电平/停止 | 示波器 |
| I2C/SPI/DMA | 对应外设后端 | 待定 | cfg_dma 资源清单 | 停止访问 | 冲突与超时测试 |

`cfg_dma.h` 可仅在有 DMA 使用需求时增加；资源检查依据实际 SDK，示例 ID 不能当真实映射。所有 HAL 共享 clock source/divider、timer prescaler、DMA controller 等资源由 Board/platform 唯一配置，普通驱动不能独自更改。

## 5. 初始化及低功耗联合验收

Startup 捕获 Reset/Wakeup 证据、关键输出安全、WDG 交接 -> SystemInit/Clock -> IRQ -> CMU/时间基准 -> MCU GPIO/PinMux -> I2C/SPI -> 外部 GPIO -> ADC/PWM/UART/CANTRCV/CAN 等 -> 上层服务 -> Runtime。实际次序按硬件依赖调整：若 RTC/WDG、复位快照或安全 GPIO 必须更早处理则前置；不要在外部 GPIO 初始化前要求其可用。CAN 控制器就绪、TXD recessive 和收发器 Normal 后才开放 TX；外设启动失败由 Board/上层判断是否阻止业务。

进入休眠前关闭新事务入口、完成或取消所有在途操作、处理安全输出、配置唤醒路径、验证 Flash/WDG/CMU/时间基准、原子式最终 pending 检查及电源切换。退出休眠先捕获证据，再恢复时钟、监测、计数域和外设状态，重新开放业务入口。复位型唤醒走 Startup，不假设 RAM 或外部芯片寄存器保持。失败路径保持业务禁止，恢复或复位按上层安全策略决定。

## 6. 文档冲突与迁移记录

| 原文/现状 | 统一规则 |
|---|---|
| 总体架构第4章 SysTick 默认时间源 | 被 System HAL 与本文覆盖；权威 timebase 独立 |
| System HAL 中 DMA 被列为资源/依赖 | 只表示私有资源，绝非公共 `hal_dma.h` |
| CAN/Power 文档中 CANTRCV 草案 | 以 06 文档细化，保留 CanSM/CanIf/Power 分层 |
| 当前 CAN frame 含 `tx_handle` 与 `timestamp_ms` | CAN 详细设计候选 raw timestamp + 独立 tx_handle 参数；需一次性迁移并更新 Shell/CanIf/Host，不在两种 ABI 间混用；保留工作台验证成果 |
| 旧 GPIO 模式 QPU/QPD 隐含 IRQ | GPIO 详细规范独立 IRQ；不得默默将语义不同的模式当相同 |
| GPIO `hal_i2c_t` 未实现 | 01 文档确定完整 7 位地址与同步事务，影子更新必须等成功 |
| UART 现有 LIN 字段 | V1.0 仅普通 UART，删除或拒绝 LIN 配置，不建立 LIN/LINTRCV |
| Timer 与 PWM/ADC 的资源交叉 | 05、04 共同约束，不动 System HAL 专用 timebase |

## 7. 交付/发布门禁（Codex）

1. 先读本文件及相关模块规范、现有源码、CVM0146 SDK/芯片参考手册/勘误/BOM；输出真实资源矩阵和差异清单。不确定的硬件参数标记 BLOCKED，不编造寄存器、时钟、通道、位宽、ISR 名。
2. 先实施 System HAL 的关键契约与 IRQ/Time，再 I2C -> 外部 GPIO；并行开展 SPI/UART、ADC/Timer/PWM、CAN/CANTRCV、CRC/Flash。每个模块保留独立提交和测试，避免无关重构。既有验证结果属于原版本，不继承为新版本的通过记录。
3. 三目标编译（BareMetal、FreeRTOS、Host），记录编译器/配置、Flash/ROM/RAM/栈、每轮 poll 最坏时间、队列高水位、ISR 延迟及实际超时；容量和时序预算由项目配置/整车需求给出，不设无依据的合格值。
4. Host 注入错误、回绕、超时、复位、休眠、事务取消，验证确定性状态机和接口语义；真实 IRQ 并发、DMA、PinMux、时钟安全、CAN 唤醒、Flash RWW、EMC/电流必须通过硬件测试，Host 不替代。
5. 发布报告包含接口变更、迁移调用点、每个验收 ID 的 PASS/FAIL/BLOCKED/NA 与证据；未实现必需能力不可标 PASS，NA 需说明产品范围。所有必需项通过后才冻结 `HAL_VERSION_STR` 并生成接口文档。严禁声称功能安全等级已满足，除非另有完整安全流程证据。
