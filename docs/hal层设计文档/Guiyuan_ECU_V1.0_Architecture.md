# 归元 ECU（Guiyuan ECU）V1.0 软件架构设计规范

| 文档属性 | 内容 |
| --- | --- |
| 版本 | V1.0 |
| 日期 | 2026-12-02 |
| 状态 | 架构设计基线（待实施及验证） |
| 项目 | [binbinqb/guiyuan-ecu](https://github.com/binbinqb/guiyuan-ecu) |
| 审查基线 | `420c588a1b34a0969719201837fdb872ece0fe81` |
| 首个目标 | CVM0146 EVB，BareMetal / FreeRTOS / Host |

> 本文用于指导归元 ECU 的整体重构与后续模块开发。文中目录、配置和接口示例是目标设计，不代表当前仓库已经实现。不得为了满足目录结构而创建大量空模块；每个里程碑均须有可运行的验收结果。

## 1. 项目定位与设计原则

归元 ECU 是面向汽车 MCU 控制器的轻量级可复用软件框架，适用于 BCM、IDM、智能配电、电源控制器和其他车载 ECU。它不是新的操作系统，也不追求完整实现 AUTOSAR 或 Zephyr。

核心目标：

- 裸机与 FreeRTOS 共用产品业务、服务、调度策略和协议栈；Host 提供第三个正式运行目标。
- 默认采用 SysTick / FreeRTOS Tick 提供 1 ms 系统时基；高精度定时及休眠计时按产品需求增加。
- 纯 C 可移植模块不包含 MCU、厂商 SDK 或 RTOS 头文件。
- HAL 采用链接期绑定；协议模块采用实例及必要的依赖注入。
- 使用静态内存、显式初始化、明确的资源所有权及有界执行预算。
- Kconfig 管理功能与构建选项；DBC、YAML 和静态 C 表管理产品数据。
- Host 仿真采用确定性虚拟时钟，配合 Unit Test、PC-SIL 和真实台架 HIL。
- 优先复用既有成熟模块，不为未来的假设需求增加无用抽象。

### 1.1 技术决策

| 设计项 | V1.0 基线 |
| --- | --- |
| 语言 | C11 为项目基线（兼容已有 C99 模块） |
| 首个 MCU | CVM0146 |
| 运行后端 | BareMetal、FreeRTOS、Host |
| 默认时间 | 32 位毫秒，1 ms Tick |
| 高精度时间 | 可选 LPIT/通用定时器，DWT 可用于运行耗时统计 |
| 内存 | 运行期静态分配；缓冲区容量显式配置 |
| HAL | 链接期选择平台实现 |
| 协议栈 | 纯 C，优先实例化，必要时分阶段适配旧代码 |
| 调度 | 静态周期任务表 + 异步事件，绝对计划节拍 |
| 功能配置 | Kconfig + defconfig |
| 数据配置 | DBC / YAML / 静态 C 表 |
| 目标构建 | 保留 Keil MDK + Arm Compiler 6 |
| Host 构建 | GCC / Clang，建议 SCons 或简单命令行构建 |
| 构建描述 | Python 生成公共 Build Manifest |
| 验证 | Host Unit / Integration / PC-SIL + EVB/HIL |

## 2. 总体架构与依赖规则

```mermaid
flowchart TD
    P[Project / Application] --> S[Services]
    P --> C[Core]
    S --> ST[Stack]
    S --> D[Drivers]
    S --> H[HAL]
    S --> C
    ST --> C
    D --> H
    D --> C
    R[Ports: BareMetal / FreeRTOS / Host] --> C
    R --> H
    PL[Platform: CVM0146 / Host] -. implements .-> H
    R -. implements runtime and clock .-> C
    B[Board configuration] --> H
    B --> D
    P --> B
```

箭头表示允许的源码依赖或实现关系（虚线）。该图不是每一次函数调用都必须经过的层级。

| 层 | 职责 | 允许依赖 | 禁止事项 |
| --- | --- | --- | --- |
| Core | 时间运算、调度、队列、CRC、错误类型、运行统计 | 标准 C、Core | 直接访问 SDK、HAL、OS |
| Stack | ISO-TP、UDS、DBC_Comm、DTC、Fee、NvM、Shell | Core、标准 C、注入接口 | HAL、Platform、RTOS、具体产品 |
| HAL | MCU 内部外设公共契约 | 标准 C、公共类型 | 暴露 SDK 数据结构、寄存器地址及 OS 对象 |
| Drivers | 外部器件控制及资源管理 | HAL、Core | 反向依赖 Services 或 Project |
| Services | ECU 服务、协议与硬件装配、实例持有 | Stack、Drivers、HAL、Core | 具体 MCU SDK |
| Ports | 运行后端、等待/唤醒、临界区、系统时钟 | Core、HAL、所选 OS | 产品业务、直接引用具体 SoC 私有头文件 |
| Platform | SoC 启动、时钟、IRQ、HAL 实现 | HAL、厂商 SDK、必要的运行端口接口 | 产品业务和协议处理 |
| Board | 板级硬件资源、极性、初始安全状态 | HAL、Drivers、板级装配接口 | 应用状态机 |
| Project | 产品应用、配置、初始化与模块装配 | 公共服务、Core、板级装配接口 | 应用业务直接访问 MCU 寄存器 |

Core 的纯算法部分不得依赖系统时钟实现。需要执行时钟读数的代码通过公共接口获取，Stack 的时间推进优先使用调用方传入的 `now_ms`。链接期绑定不代表允许任意层反向包含具体实现头文件。

### 2.1 模块设计约束

- 模块对外接口明确参数有效范围、调用上下文、初始化顺序、错误及完成语义。
- 可变状态由唯一所有者维护；ISR 与任务共享的数据必须定义同步机制。
- 纯算法模块不必提供 `run()`；只有需要周期或事件推进的模块才提供运行入口。
- 不要求旧协议一次性全部改造成多实例。适配阶段应记录全局状态限制，不得宣称已支持多实例。
- 遵循现有 `AGENTS.md` 及编码规范：公开符号按功能命名，不额外添加项目名前缀；私有符号使用 `static`。

## 3. 目标目录组织

```text
guiyuan-ecu/
├── core/
│   ├── time/
│   ├── scheduler/
│   ├── queue/
│   ├── event/
│   ├── error/
│   └── crc/
├── hal/
│   ├── gpio.h
│   ├── adc.h
│   ├── can.h
│   ├── lin.h
│   ├── pwm.h
│   ├── timer.h
│   ├── uart.h
│   ├── spi.h
│   ├── i2c.h
│   ├── flash.h
│   ├── watchdog.h
│   └── power.h
├── ports/
│   ├── baremetal/       # runtime.c、time.c、critical.c
│   ├── freertos/        # runtime.c、time.c、critical.c
│   └── host/            # runtime.c、time.c、critical.c
├── platform/
│   ├── cvm0146/         # startup、soc、各 HAL 实现
│   ├── host/            # 虚拟 GPIO、CAN、ADC、Flash 等
│   └── boards/
│       ├── cvm0146_evb/
│       └── bcm_v1/
├── drivers/
│   ├── rs2260/
│   ├── tca9539/
│   ├── nsd5604/
│   ├── mpq6610/
│   ├── hsd/
│   └── eeprom/
├── stack/
│   ├── isotp/
│   ├── uds/
│   ├── dtc/
│   ├── fee/
│   ├── nvm/
│   ├── dbc_comm/
│   └── shell/
├── services/
│   ├── can/
│   ├── com/
│   ├── signal/
│   ├── diag/
│   ├── io/
│   ├── storage/
│   ├── console/
│   ├── health/
│   └── ecu/
├── project/
│   ├── cvm0146_can_diag/
│   ├── cvm0146_boot/
│   └── bcm/
├── scripts/
│   ├── build/
│   └── generators/
│       ├── dbc/
│       ├── io/
│       ├── diag/
│       └── nvm/
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── sil/
│   └── hil/
├── docs/
├── Kconfig
├── AGENTS.md
└── README.md
```

当前仓库的 `core/runtime.h`、`core/periodic.*`、Keil 双 Target、板级心跳以及已验证的 SDK 启动流程应尽量保留。目录迁移必须伴随 include 路径、构建清单和测试的同步修改。

## 4. 系统时间设计

### 4.1 SysTick 默认时间源

```mermaid
flowchart TD
    A[Application / Services] --> T[Unified Time API]
    T --> B[BareMetal: SysTick 1 ms]
    T --> F[FreeRTOS: OS Tick 1 ms]
    T --> H[Host: Virtual Clock]
    A -. optional .-> U[High resolution timer]
```

与旧版使用 LPIT 作为统一毫秒时基不同，V1.0 默认不占用 LPIT 通道。裸机由 SysTick ISR 累计毫秒；FreeRTOS 由内核拥有 SysTick 向量并维护 Tick；Host 由测试主动推进虚拟时间。

时间起点定义为所选运行后端时钟开始计数。任何依赖时间的协议、周期任务和业务初始化必须在有效时间源建立后执行，或明确延迟到 Runtime 首次运行时。FreeRTOS 启动前的 Tick 不代表已经过去的物理时间；启动耗时若需统计，另设平台启动计时。

### 4.2 公共时间接口

`core/time/time.h`（示意）：

```c
#ifndef CORE_TIME_H
#define CORE_TIME_H
#include <stdint.h>
#include <stdbool.h>

typedef uint32_t time_ms_t;

time_ms_t time_now_ms(void);
time_ms_t time_now_ms_from_isr(void);

static inline uint32_t time_elapsed(time_ms_t now, time_ms_t start)
{
    return now - start;
}

static inline bool time_due(time_ms_t now, time_ms_t deadline)
{
    return (uint32_t)(now - deadline) < UINT32_C(0x80000000);
}
#endif
```

| 项目 | 约束 |
| --- | --- |
| 时间类型 | `uint32_t` |
| 单位 | 毫秒 |
| 分辨率 | 1 ms |
| 完整回绕 | 约 49.71 天 |
| 期限比较 | 两时间点真实距离必须小于半回绕（约 24.85 天） |
| 超时比较 | 使用公共 helper，不直接使用 `now >= deadline` |
| 无期限 | 用独立标志表示，不占用合法时间戳作为哨兵 |
| 跨上下文 | 任务与 ISR 分别调用相应 API |

`time_elapsed()` 只适用于确定 `start` 不晚于 `now` 的情况，且实际间隔未超过完整回绕。不能用无符号差值掩盖非法时间顺序。

### 4.3 裸机后端

`ports/baremetal/time.c`（示意）：

```c
#include <stdint.h>
static volatile uint32_t tick_ms;

void SysTick_Handler(void)
{
    tick_ms++;
}

uint32_t time_now_ms(void)
{
    return tick_ms;
}

uint32_t time_now_ms_from_isr(void)
{
    return tick_ms;
}
```

SysTick 初始化由运行后端通过平台公共接口完成，使用实际核心时钟配置 1 ms 中断。CVM0146 上应验证对齐的 32 位读写语义、ISR 优先级和实际 Tick 周期；禁止其他模块写入 `tick_ms`。该示例不是适用于所有 MCU 的通用并发实现。

### 4.4 FreeRTOS 后端

`ports/freertos/time.c`（示意）：

```c
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

_Static_assert(configTICK_RATE_HZ == 1000U, "1ms system tick required");
_Static_assert(sizeof(TickType_t) == sizeof(uint32_t), "32-bit tick required");

uint32_t time_now_ms(void)
{
    return (uint32_t)xTaskGetTickCount();
}

uint32_t time_now_ms_from_isr(void)
{
    return (uint32_t)xTaskGetTickCountFromISR();
}
```

FreeRTOS 统一拥有 SVC、PendSV、SysTick 向量。ISR API 只能在满足所用 FreeRTOS Port 的系统调用 IRQ 优先级限制的上下文调用。高于该优先级的 ISR 若需要时间戳，应使用独立的 ISR 安全硬件计数接口，或采用延后处理机制。

### 4.5 Host 后端

```c
#include <stdint.h>
static uint32_t virtual_time_ms;

uint32_t time_now_ms(void) { return virtual_time_ms; }
uint32_t time_now_ms_from_isr(void) { return virtual_time_ms; }
void host_time_advance(uint32_t delta_ms) { virtual_time_ms += delta_ms; }
```

Host 首版单线程执行，时间由测试驱动，不依赖系统墙钟。`host_time_advance()` 只修改时间；按顺序执行中间计划任务或故意跳过时间由 Host Runtime/Test Harness 负责，二者不得混淆。

### 4.6 可选高精度时基与低功耗

| 使用场景 | 默认 1 ms | 额外要求 |
| --- | --- | --- |
| CAN 周期发送、DBC 超时 | 可用 | 验证调度抖动及负载 |
| BCM 输入消抖与控制 | 可用 | 按产品周期要求验收 |
| UDS P2/P2*、S3 | 可用 | 按实际事件时间及协议语义处理 |
| ISO-TP 毫秒级 STmin | 可用 | 保证量化误差不导致提前发送 |
| ISO-TP 亚毫秒 STmin | 不保证精确间隔 | 高精度时钟 + 硬件唤醒 + TX 完成语义 |
| Flash 长时间阻塞 | 可能丢 Tick | 实测，必要时使用独立计数器 |
| 深度休眠 | 不保证连续 | RTC / 低功耗定时器及恢复策略 |
| 运行耗时统计 | 粗粒度 | DWT 或通用定时器 |

若需要高精度功能，`hal_clock_raw()` 无状态、ISR 安全；时间换算及回绕扩展由 Core 的单一上下文处理。原始计数频率、回绕周期、最大读取间隔及时间戳有效年龄由配置与测试共同约束。64 位软件时间不能自动补偿硬件计数器多次回绕。

高精度期限不能仅靠 `ulTaskNotifyTake()` 的 Tick 超时实现；应使用硬件定时器产生唤醒事件。1 ms 系统时基下，STmin 需采用不会提前发送的保守间隔并验证对端超时。若无法满足目标协议时序，则不得宣称支持该配置。

SysTick 丢 Tick、Tickless Idle 及休眠补时属于必须验证的时间连续性问题。若产品不能容忍误差，允许将 LPIT 等独立时间源切换为系统时基，而不修改上层接口。

## 5. Core 与公共调度器

Core 由纯 C 时间运算、周期调度、静态队列、事件、CRC、错误定义与统计组成。Health 及看门狗策略属于 Services。

### 5.1 周期任务表

```c
typedef void (*task_fn_t)(uint32_t now_ms);

typedef struct {
    const char *name;
    task_fn_t run;
    uint32_t period_ms;
    uint32_t phase_ms;
} task_config_t;

static const task_config_t task_table[] = {
    { "io_scan",     io_service_run,      5U,  0U },
    { "com",         com_service_run,     1U,  0U },
    { "diagnostic",  diag_service_run,    1U,  0U },
    { "application", app_run,            10U,  2U },
    { "storage",     storage_service_run, 5U,  1U },
    { "shell",       console_run,         5U,  3U },
    { "health",      health_run,         20U,  0U },
};
```

任务周期为示意，不是量产产品的固定参数。任务配置与运行状态分离；运行状态记录下一期限、次数、漏周期、最大耗时及超限。首版静态顺序执行，不引入动态注册、动态优先级或复杂任务依赖图。

周期以计划时间而非实际执行时间推进。例如 10 ms 周期任务延迟到 36 ms 执行，下一计划点仍为 40 ms。普通通信任务可跳过历史执行点并统计漏周期；安全控制任务须根据产品要求定义降级或故障动作。

保留当前 `periodic_take()` 的无漂移思想；调用前验证周期非零、时间顺序及有效时间跨度。错误通过状态返回或独立的 checked helper 表达，不能让无效输入触发除零或巨大补算。

### 5.2 每轮运行

```text
run_once(now_ms)
  1. 在规定预算内消费接收事件（保留事件时间戳）
  2. 推进已到期的协议及周期任务
  3. 处理产品业务和输出请求
  4. 推进异步存储、Console 等有界工作
  5. 更新调度统计与健康检查点
  6. 返回运行后端；后端判断是否还有待处理工作
```

该顺序是参考，诊断收帧与超时之间必须有明确的先后规则：先处理属于当前会话且截止时间前已到达的帧，再判定相应超时；积压超出预算时记录故障并终止受影响的传输，避免无界追赶。持续 RX 不能饿死周期任务，低优先级工作也不能无限占用 CPU。

### 5.3 Runtime 公共接口

保留现有最小接口作为 M0 基线：

```c
typedef void (*runtime_step_fn)(uint32_t now_ms);
void runtime_run(runtime_step_fn step);
```

后续 M1 增加事件唤醒、待处理工作判断及必要的等待接口。可以使用固定 1 ms 唤醒 + ISR 即时通知；若需要更长休眠或精确期限，再增加最近 deadline 查询，不强制所有模块实现 `xxx_run() -> deadline`。

## 6. 执行上下文、中断和队列

```mermaid
flowchart TD
    A[CAN ISR] --> Q1[RX Queue]
    B[UART ISR] --> Q2[Byte Queue]
    C[ADC ISR] --> Q3[Sample Event]
    Q1 --> R[Common Runtime / run_once]
    Q2 --> R
    Q3 --> R
    R --> S[Protocol + Services + Application]
```

### 6.1 BareMetal

主循环执行 `run_once(time_now_ms())`；无待处理事件及到期任务时进入 WFI 或平台定义的等待。进入休眠前的检查与唤醒机制必须消除检查后、WFI 前事件已发生导致的竞争，具体实现由 Port/HAL 完成并测试，不在业务代码散布关中断操作。

### 6.2 FreeRTOS

首版采用一个静态 Runtime Task 执行所有公共服务、协议和应用；ISR 使用合法优先级的 task notification 唤醒。RTOS 的 Idle Task 与必要的内核任务不属于产品业务任务。

等待应有上限以保证周期任务推进；剩余队列工作未处理完时不得直接睡眠。只有硬实时闭环、安全监督或其他明确独立时序需求出现时，才增加额外任务。额外任务通过消息或明确同步接口与 Runtime 交互。

### 6.3 ISR 约束

ISR 负责读取硬件、复制必要数据、记录时间戳、发布事件和唤醒；不直接运行 UDS、DBC 解码、业务状态机或阻塞式 Flash 操作。发送完成、Bus-Off 等事件同样经过明确的事件路径。

每个 SPSC 队列必须只有一个实际生产者和一个消费者。多 CAN 控制器或多个可嵌套中断不得未经同步地写入同一 SPSC 队列。可采用每个独立生产者的静态队列或经过验证的同步机制；发布与消费须满足内存顺序，不能仅凭 `volatile` 声称线程安全。

队列满时首版默认保留已入队数据、丢弃新数据并记录计数。诊断传输受影响时明确结束或恢复策略。队列容量需根据最坏输入速率、最大服务间隔和内存预算确定。

## 7. HAL 硬件抽象

HAL 只描述 MCU 内部外设及平台能力，不包含产品逻辑或外部器件业务。每个目标链接一份实现，不需要 HAL Ops 全局函数指针表。多实例外设通过通道或资源句柄区分。

| HAL | 职责 |
| --- | --- |
| GPIO | 输入、输出、初始电平、边沿中断 |
| ADC | 单次/连续采样、硬件触发、DMA、完成状态 |
| CAN | 初始化、过滤、收发、确认、控制器状态、Bus-Off |
| LIN | 帧收发、错误状态、必要时序能力 |
| PWM | 频率、占空比、启停 |
| UART | 轮询、中断、按需 DMA |
| SPI / I2C | 同步或异步事务、忙及完成语义 |
| Flash | 读取、擦除、编程、能力与状态查询 |
| Timer | 硬件计数、触发、按需高精度唤醒 |
| Watchdog | 配置、喂狗、状态及复位原因关联 |
| Power | 休眠、唤醒及复位原因 |

公开类型不直接暴露厂商 SDK 类型。板级配置负责资源、有效电平及引脚复用。平台适配优先使用厂商驱动，只有驱动能力不足时才在平台层访问寄存器并记录理由。

### 7.1 CAN HAL 接口示例

```c
typedef struct {
    uint32_t id;
    uint32_t timestamp_ms;
    uint8_t channel;
    uint8_t flags;
    uint8_t length;
    uint8_t data[64];
} can_frame_t;

result_t can_init(uint8_t channel);
result_t can_start(uint8_t channel);
result_t can_stop(uint8_t channel);
result_t can_send(uint8_t channel, const can_frame_t *frame);
result_t can_receive(uint8_t channel, can_frame_t *frame);
result_t can_get_status(uint8_t channel, can_status_t *status);
```

上述是契约示意，实际接口须进一步定义标准/扩展帧、经典 CAN/CAN FD、DLC 合法长度、过滤器、发送请求标识、时间戳来源及确认事件。避免通道参数与帧内通道字段不一致，最终接口应选择唯一权威来源或验证两者一致。

| 返回状态 | 语义 |
| --- | --- |
| OK | 请求已被接受，不代表发送或擦写已完成 |
| BUSY | 资源暂不可用，请求未接受 |
| OFFLINE | 控制器或服务未在线 |
| INVALID | 参数或配置无效 |
| TIMEOUT | 超过操作时限 |
| FAILED | 操作失败 |

明确调用者缓冲区何时可复用：首版 CAN 提交可采用同步复制到驱动拥有的缓冲区；异步 Flash 则应明确数据寿命及完成通知。发送实际结果通过带标识的确认事件上报。

### 7.2 外部器件 Drivers

RS2260、TCA9539、NSD5604、MPQ6610、智能 HSD、LSD、EEPROM 和收发器均在 Drivers 中封装。驱动负责器件控制和硬件状态，不实现车灯、雨刮、门锁等产品策略。

## 8. Stack 可移植模块

Stack 中包含协议和算法，原则上可脱离 MCU 独立测试。各模块持有显式状态、静态缓冲区及配置；必要的硬件行为通过回调注入。

### 8.1 实例与依赖注入示例

```c
typedef struct isotp_ctx isotp_ctx_t;
typedef struct isotp_config isotp_config_t;

typedef struct {
    result_t (*send)(void *user, const uint8_t *data, uint16_t length);
    void *user;
} isotp_ops_t;

result_t isotp_init(isotp_ctx_t *ctx,
                    const isotp_config_t *cfg,
                    const isotp_ops_t *ops);
void isotp_receive(isotp_ctx_t *ctx, const uint8_t *data,
                   uint16_t length, uint32_t rx_time);
void isotp_run(isotp_ctx_t *ctx, uint32_t now_ms);
```

示例仅表示架构边界，并非完整 ISO-TP API。实现需提供实例的静态分配方式、连接配置、TX 确认、流控、发送/接收缓冲区、完成及错误处理。`ctx` 与配置、回调的寿命必须明确。

### 8.2 既有代码复用策略

| 模块 | 路线 |
| --- | --- |
| ISO-TP | 优先评估成熟代码，修复时序、发送忙与边界问题 |
| UDS | 复用成熟服务，统一检查、分发与配置 |
| DBC_Comm | 优化现有实现，避免重复周期调度 |
| Fee / NvM | 复用可验证实现，重点测试掉电与恢复 |
| DTC | 独立故障状态管理及配置化策略 |
| Shell | 复用已有命令解释器，独立字节流接口 |
| CRC / Ring Buffer | 优先选用成熟且许可证合适的实现（如 lwrb），验证并发约束 |

旧模块迁入前检查许可证、全局状态、编译器扩展、边界条件、时间依赖、缓冲区所有权及测试覆盖。先用适配层隔离旧实现，确有多实例需求时再重构。未经逐文件阅读及测试，不认定旧代码可原样迁移。

## 9. CAN、COM 与 Signal Service

```mermaid
flowchart TD
    BUS[CAN bus] <--> H[CAN HAL]
    H <--> CAN[CAN Service]
    CAN <--> COM[COM / DBC_Comm / Codec]
    CAN <--> DIAG[Diag Service]
    COM <--> SIG[Signal Service]
    SIG <--> APP[Application]
    DIAG <--> TP[ISO-TP]
    TP <--> UDS[UDS]
    UDS <--> DATA[DID / DTC / Storage / Product bindings]
```

### 9.1 CAN Service

- 以通道、ID、帧格式为路由匹配依据，明确经典 CAN 与 CAN FD 的适用规则。
- 接收从静态队列消费，记录丢帧、峰值及错误。发送按所有者及优先级管理，诊断可预留发送邮箱。
- 发送接受与实际发送完成区分；忙状态采取有界重试，不丢失 ISO-TP 连续帧序号和偏移。
- Bus-Off 状态机管理离线、等待、恢复及连续故障；快慢恢复策略由项目配置和实际网络要求确定。
- 周期、事件发送、超时及错相只设一个明确所有者。DBC_Comm 若负责报文周期，公共调度器仅推进 DBC_Comm。

### 9.2 DBC 生成链

```text
network.dbc + network/signal mapping YAML
    -> Python + cantools + generator
    -> dbc_codec.c/.h
    -> com_cfg.c/.h
    -> signal_cfg.c/.h
    -> can_route_cfg.c/.h
```

DBC 是 CAN 报文与其网络信号定义的来源。解析 ID、长度、起始位、字节序、符号、缩放及已有周期属性。超时、业务信号映射、通道、节点和缺失的周期信息由补充配置提供。重名、路由冲突、无效长度、信号重叠（考虑合法复用信号）、不一致的周期所有者均应在生成阶段报告。

### 9.3 轻量 Signal Service

不实现完整 AUTOSAR RTE 或动态消息总线。采用静态类型安全接口和明确写入者，实现网络信号、I/O 逻辑信号与应用之间的解耦。

| 属性 | 含义 |
| --- | --- |
| Value | 当前值 |
| Validity | 有效、无效、未初始化、超时等 |
| Timestamp | 最近有效更新或约定的事件时间 |
| Timeout | 配置的失效期限 |
| Initial Value | 初始值 |
| Invalid Value | 配置的失效替代值（若需要） |
| Source / Owner | 信号来源及唯一写入者 |

```c
uint16_t speed;
signal_status_t status = signal_read_vehicle_speed(&speed);
if (status == SIGNAL_VALID) {
    /* 业务使用有效车速 */
}
signal_write_headlamp_status(true);
```

示例接口由信号配置生成。通信层负责网络信号与逻辑信号的绑定；应用不得直接依赖 DBC 报文结构体。超时判定应以实际接收事件时间而非处理延迟为准；替代值不能掩盖失效状态。多信号一致性如有要求，采用快照或显式提交边界。

## 10. I/O Service 与硬件资源管理

```mermaid
flowchart TD
    APP[BCM Application] --> IO[I/O Service]
    IO --> DIN[DIN / AIN]
    IO --> OUT[DOUT / PWM / HSD / LSD / Relay]
    DIN --> GPIO[GPIO / ADC]
    DIN --> MUX[RS2260 / TCA9539]
    OUT --> DRV[Output drivers]
    DRV --> HAL[HAL]
    MUX --> HAL
```

I/O Service 使用逻辑通道隔离物理资源、消抖、滤波、采样有效性、输出状态与诊断。支持以下输入路径：

| 类别 | 物理路径 |
| --- | --- |
| DIN | 外部输入 -> GPIO |
| DIN | 外部输入 -> RS2260 -> GPIO |
| DIN | 外部输入 -> TCA9539 |
| AIN | 外部输入 -> ADC |
| AIN | 外部输入 -> RS2260 -> ADC |
| 电流反馈 | HSD/LSD CS -> ADC 或经过 MUX -> ADC |

```c
result_t io_din_read(io_channel_t channel, bool *value);
result_t io_ain_read(io_channel_t channel, int32_t *value);
result_t io_dout_write(io_channel_t channel, bool value);
result_t io_pwm_write(io_channel_t channel, uint16_t duty);
result_t io_get_status(io_channel_t channel, io_status_t *status);
```

需定义模拟量单位、PWM 范围、数据有效性和输出接受/实际反馈的区别。应用只使用逻辑通道，不直接控制 MUX 地址线及驱动芯片。

### 10.1 逻辑通道配置示例

以下引脚及通道仅为示意，不代表实际 BCM PCB 资源：

| 逻辑通道 | 后端 | 物理资源 | 处理 |
| --- | --- | --- | --- |
| IGNITION | GPIO | PTA10 | 20 ms 消抖 |
| DOOR_LEFT | RS2260 | MUX0_CH2 | 30 ms 消抖 |
| BATTERY_VOLTAGE | ADC | ADC0_CH5 | 滤波与比例换算 |
| HSD1_CURRENT | ADC | ADC0_CH8 | 电流换算 |
| HEADLAMP_LOW | HSD | HSD0_CH0 | 输出诊断 |
| DOOR_LOCK | Relay | RELAY0_CH3 | 安全状态 |

新增器件时添加器件驱动与 I/O 后端适配，不改变应用接口。共享 RS2260 ABC 地址线应由统一 MUX 资源所有者管理；地址改变、稳定等待、采样及资源释放形成完整事务，禁止两个模块独立操作共享地址线。多个可同时采样的 MUX 由板级能力配置决定。

输出需定义上电初值、默认值、故障安全值、诊断反馈和仲裁规则。硬件 Limp Home 的安全接管优先级独立于软件普通输出请求。

## 11. 诊断、持久化与 ECU 管理

### 11.1 ISO-TP 与 UDS

每个需要独立状态的诊断连接具有独立实例或明确的单实例限制。ISO-TP 管理 BS、STmin、N_Bs、N_Cr 等时序；TX 提交与实际确认分开。连续帧发送忙采取有界重试，超时或失败时复位受影响传输状态。

UDS 分发器统一进行长度、会话、安全级、条件与 NRC 检查。各服务实现业务逻辑；长操作按协议要求管理 P2/P2* 与 0x78，不允许无界 Pending。安全访问不得使用固定种子；具体算法、种子质量、密钥验证、重试限制、锁定和复位持久化由产品安全需求定义并验证。

| 服务 | 归属 / 计划 |
| --- | --- |
| 0x10 | 会话管理 |
| 0x11 | ECU Reset 适配，明确响应完成后执行复位 |
| 0x14 / 0x19 | DTC 清除 / 查询 |
| 0x22 / 0x2E | DID 读写 |
| 0x27 | Security Access |
| 0x28 | 通信控制 |
| 0x2F | I/O 控制（按产品需求） |
| 0x31 | Routine Control |
| 0x3E | Tester Present |
| 0x85 | DTC Setting |
| 0x34 / 0x36 / 0x37 | 优先放在独立 Bootloader 工程 |

M5 首版优先 0x10、0x11、0x22、0x2E、0x27、0x3E；其他服务按依赖和产品需求扩展。DID、DTC、会话、安全权限、长度、服务回调通过静态配置或 YAML 生成。

### 11.2 Fee / NvM

```text
Application -> Storage Service -> NvM -> Fee -> Flash HAL -> DFlash / Host Flash
```

NvM 提供块读写、ReadAll、默认值、CRC、忙状态、完成通知；Fee 提供扇区管理、记录更新、垃圾回收和掉电恢复。可复用已有乒乓扇区方案，需验证提交标记、记录有效性、数据对齐、世代回绕、取消及偏移读取语义。

Flash 操作以有界异步状态机推进，每轮工作量有限；擦除/编程是否阻塞 CPU 取指、中断或 CAN 仍取决于 MCU 硬件，必须实测。禁止把拆分软件状态机等同于 Flash 硬件非阻塞。若介质为外置 EEPROM，由 Storage 选择相应驱动及持久性契约。

DTC 状态位、去抖、确认、老化、冻结帧与故障存储依据产品诊断需求实现，持久化通过 NvM。

### 11.3 ECU 状态机

```mermaid
stateDiagram-v2
    [*] --> RESET
    RESET --> STARTUP
    STARTUP --> RUN: 初始化成功
    STARTUP --> FAULT: 必需步骤失败
    RUN --> PRE_SLEEP: 满足休眠申请
    PRE_SLEEP --> RUN: 休眠取消
    PRE_SLEEP --> SLEEP: 输出及存储交接完成
    SLEEP --> WAKEUP: 合法唤醒
    WAKEUP --> RUN: 恢复成功
    WAKEUP --> FAULT: 恢复失败
    RUN --> FAULT: 严重故障
    FAULT --> LIMP_HOME: 产品支持降级
    FAULT --> RESET: 按恢复策略
```

状态及转移是产品级示意。真实休眠、唤醒、故障降级和恢复条件由产品定义，硬件 Limp Home 的独立安全功能不依赖软件状态机成功执行。

### 11.4 初始化与健康监督

启动顺序：平台启动与时钟 -> 读取复位原因 -> 板级安全输出 -> 队列和服务初始化 -> Runtime 时间和通知可用 -> 启用异步接收/中断 -> 正常运行。时间依赖初始化应服从第 4.1 节的后端约束。必需步骤失败记录错误并保持安全状态；可选模块降级由项目定义。

将当前 EVB 关闭看门狗的逻辑从通用 `soc_init()` 中分离，作为显式样板策略。产品 Health Service 根据各活动的检查点、周期和进展喂狗；不在 ISR 或每轮主循环无条件喂狗。对于单 Runtime Task，需验证卡死时硬件看门狗仍能独立复位；健康监督不是对硬件安全机制的替代。

### 11.5 Bootloader

独立 Boot 工程和链接布局，Boot/App 共享可校验的镜像布局、元数据、向量表及跳转/复位契约。先验证单镜像升级与失败恢复，再按产品需求实现 A/B 槽、试运行确认、回滚及防降级。CVM0146 的 Flash 容量、分区、RWW 约束及真实擦写时序须单独确认。

## 12. Host / PC-SIL 仿真平台

Host 是第三个正式运行目标，与目标固件共用 Core、Stack、Services 和产品应用。首版不开发 GUI，不依赖实际网络或物理时间即可运行单元测试。

| 虚拟资源 | 验证能力 |
| --- | --- |
| Time | 确定性推进、超时、周期、回绕 |
| GPIO / ADC | 输入注入、输出观测、模拟异常值 |
| CAN | 帧注入、TX 检查、忙、确认延迟、Bus-Off |
| Flash | 擦写粒度、对齐、位编程限制、部分写入、掉电 |
| Watchdog / Reset | 监督故障、逻辑复位、保留持久化数据 |

```c
/* Host 测试辅助 API 示意，不是产品 HAL。 */
host_gpio_set(IO_IGNITION, true);
host_gpio_set(IO_LIGHT_SWITCH, true);
host_runtime_advance(100U);
assert(host_gpio_get(IO_HEADLAMP_LOW) == true);
```

Host 测试接口通过逻辑通道映射到虚拟硬件，不能污染产品 API。虚拟时钟推进应能逐个执行计划事件，也应支持故意跳时以注入超限。

### 12.1 测试分级

| 级别 | 验证范围 |
| --- | --- |
| Unit | 时间、队列、CRC、独立协议状态机 |
| Integration | CAN + ISO-TP + UDS + NvM 联合运行 |
| PC-SIL | 完整应用，虚拟 I/O、CAN 和 Flash |
| EVB/HIL | 真实 MCU、Kvaser、总线负载、硬件时序及故障 |

Kvaser 台架脚本与 Host 用例尽量共享刺激及断言模型，只更换传输后端。Host CI 不依赖 Keil 许可证；目标编译与烧录在可用台架环境运行。

Fee 掉电测试需要在每个可注入点（擦除、记录头、数据、CRC、提交标记、回收）模拟断电并复位，验证旧数据或完整的新数据能够按契约恢复。模拟 Flash 不是简单可任意覆写的 RAM 数组。

Host 不能替代真实的 IRQ 延迟、总线仲裁、Flash 取指阻塞、低功耗电流及硬件安全测试。

## 13. 配置与构建体系

### 13.1 配置职责

| 类型 | 格式 | 内容 |
| --- | --- | --- |
| 功能配置 | Kconfig / defconfig | 后端、模块启停、驱动模式、容量 |
| 硬件资源配置 | 静态 C 表，后续 YAML | 引脚、ADC、MUX、外部芯片 |
| 产品数据配置 | DBC / YAML | 报文、信号映射、DID、DTC、NvM |

示例（尚未实现）：

```kconfig
CONFIG_FREERTOS=y
CONFIG_TICK_HZ=1000
CONFIG_CAN=y
CONFIG_CAN_CHANNEL_COUNT=3
CONFIG_CAN_RX_QUEUE_SIZE=64
CONFIG_COM=y
CONFIG_SIGNAL=y
CONFIG_ISOTP=y
CONFIG_UDS=y
CONFIG_IO=y
CONFIG_RS2260=y
CONFIG_TCA9539=y
CONFIG_NVM=y
CONFIG_FEE=y
CONFIG_SHELL=y
CONFIG_SHELL_BACKEND_RTT=y
# CONFIG_HIGH_RES_TIME is not set
```

具体启用项必须满足依赖和板级能力。禁止无提示回退到不满足请求的配置。生成器进行跨表冲突、资源、依赖、容量和取值检查；C `_Static_assert` 用于可表达的编译期不变量（常量范围、结构大小、对齐、缓冲区容量）。最坏队列需求仍需基于负载模型及实测验证。

### 13.2 产品配置目录

```text
project/bcm/
├── config/
│   ├── bcm_defconfig
│   ├── board.yaml
│   ├── io.yaml
│   ├── network.dbc
│   ├── signals.yaml
│   ├── diagnostic.yaml
│   └── nvm.yaml
└── src/
    ├── main.c
    ├── app_init.c
    ├── app_light.c
    ├── app_wiper.c
    ├── app_door.c
    └── app_hvac.c

build/<project>/<target>/generated/
    autoconfig.h
    board_cfg.c/.h
    io_cfg.c/.h
    dbc_codec.c/.h
    com_cfg.c/.h
    signal_cfg.c/.h
    diag_cfg.c/.h
    nvm_cfg.c/.h
```

生成物按 Target 隔离；与前一版示意的 `project/bcm/generated/` 相比，这里明确采用独立构建目录以避免裸机、FreeRTOS、Host 配置串用。生成物禁止手工修改，生成器需具备确定性及明确错误提示。源码管理策略应区分原始配置和可复现产物。

### 13.3 公共 Build Manifest

保留当前 `configure.py`、`prebuild.py` 以及 Keil 双 Target 的工作成果，逐步提取公共 Manifest；不强制迁移 CMake。

```mermaid
flowchart TD
    K[Kconfig + defconfig] --> G[Python configuration generator]
    D[DBC / YAML / C tables] --> G
    G --> M[Resolved Build Manifest]
    M --> KEIL[Keil project]
    M --> HOST[SCons / GCC / Clang]
    M --> CI[CI checks]
```

Manifest 至少包含项目、板型、SoC、运行后端、解析配置、源码、include 路径、宏、编译/链接选项、生成文件、SDK/工具版本及依赖指纹。不同工具链可拥有明确的后端专用选项，但不得维护两套独立且容易分叉的公共源码选择逻辑。

固件版本记录 Git commit、dirty 状态、Target、配置及工具链/SDK 版本。生成器和 prebuild 核对输入与产物的一致性。构建与链接 Map 检查向量唯一性、内存、静态栈、选定模块和未启用模块的裁剪结果。

## 14. Shell 与运行可观测性

```text
Shell parser -> Console Service -> RTT / UART -> HAL or transport adapter
```

Shell 命令与传输解耦；支持 RTT 非阻塞、UART 轮询及中断模式，DMA 按需增加。限制每轮接收、解析及发送字节数，传输积压或 RTT 未连接不能影响 CAN、UDS 或喂狗。命令必须受配置和产品调试权限限制，量产固件可关闭或仅保留查询能力。

建议首批命令：`help`、`version`、`tasks`、`stats`、`can stats`。记录启动错误、漏周期、运行预算超限、队列峰值、丢帧、Bus-Off、诊断超时、存储错误和健康状态。模块内部统计可保留，公共查询应避免跨上下文数据竞争。

## 15. 实施里程碑及验收

| 阶段 | 实施范围 | 验收门槛 |
| --- | --- | --- |
| M0 基础重构 | SysTick、Runtime、Time、依赖整理、Host 最小目标 | 原双 Target 心跳正常；Host 时间与周期回绕测试通过；构建配置一致 |
| M1 Core | Scheduler、Queue、Event、Error、运行统计 | 无漂移、漏周期、非法参数、满溢及唤醒竞争测试 |
| M2 Shell | RTT、UART、Console、Shell | 基础命令可用；积压/断连不阻塞调度 |
| M3 CAN | CAN HAL、CAN Service、路由、TX 确认、Bus-Off | Host 与 EVB 收发、忙、错误、恢复测试；测量周期偏差 |
| M4 COM / Signal | cantools、DBC_Comm、逻辑信号 | 编解码、周期、超时、映射、生成器错误用例 |
| M5 UDS | ISO-TP、UDS、DID、会话、安全访问 | 单/多帧、流控、时序、NRC、权限及异常传输 |
| M6 I/O | GPIO、ADC、PWM、MUX、扩展 GPIO、HSD/LSD | 直连及 MUX 输入、共享资源、输出安全态及真实板验证 |
| M7 存储与故障 | Fee、NvM、DTC、Health | 掉电注入、读写恢复、Flash 时序影响、看门狗监督 |
| M8 BCM 样板 | 灯光、门锁、雨刮、车窗、低功耗 | PC-SIL 与真实产品功能、故障与休眠唤醒测试 |
| M9 Boot / 复用 | Boot 升级、第二板型或 MCU | 升级失败恢复；复用应用和测试并记录实际移植变更 |

里程碑顺序是建议，不强制阻塞可并行的独立工作。若 M5 安全访问或诊断服务依赖持久化，应在 M5 先建立必要的存储能力或明确仅仿真/开发态，不应把测试桩当作量产安全方案。

### 15.1 M0 实施清单（供 Codex 使用）

- [ ] 读取 `AGENTS.md`、`docs/coding-standards.md`、现有 `architecture.md` 与 `configuration.md`，保存当前基线构建/台架证据。
- [ ] 保留当前 Keil 双 Target、SDK 启动和心跳应用；不修改与 M0 无关的业务逻辑。
- [ ] 建立统一 Time API 与回绕比较规则；由对应 Port 提供时钟读数。
- [ ] 裸机 SysTick ISR 累计 1 ms；FreeRTOS 直接使用 32 位 1 kHz Tick；明确各向量归属。
- [ ] 默认去除 LPIT 系统时基依赖；检查删除相关驱动前是否存在其他使用者。
- [ ] 完善 `periodic_take()`：零周期、非法时间顺序、回绕及漏周期处理。
- [ ] 解除 Ports 对具体平台私有头文件的直接依赖，建立必要的公共等待、初始化及唤醒契约。
- [ ] 将 EVB 关闭看门狗的逻辑与通用 SoC 初始化分离；保持样板行为并明确产品默认策略。
- [ ] 增加 Host 最小 Runtime、虚拟时基与最小板级/心跳适配。
- [ ] 增加 Host 自动化测试构建；公共源码选择使用同一配置依据。
- [ ] 更新 `architecture.md`、`configuration.md`、README、AGENTS.md 中受影响的内容。
- [ ] 回归 BareMetal、FreeRTOS、Host 三目标，记录实际测试结果、Map 及未验证事项。

### 15.2 M0 最小验收用例

| ID | 检查 | 通过条件 |
| --- | --- | --- |
| TIME-01 | 基本时间 | 1 ms Tick 单调推进，读取不改变时间 |
| TIME-02 | 回绕 | `UINT32_MAX` 附近的期限、经过时间与周期正确 |
| TIME-03 | 非法参数 | 周期 0、非法顺序及超范围配置被拒绝或明确处理 |
| TIME-04 | 周期无漂移 | 延迟执行后仍按原始计划推进，漏周期正确 |
| RUN-01 | BareMetal 心跳 | 按现有 500 ms 配置运行，节拍满足台架预算 |
| RUN-02 | FreeRTOS 心跳 | 同一应用与配置运行，向量无冲突 |
| RUN-03 | Host 心跳 | 无实际等待，虚拟时间触发相同逻辑 |
| BUILD-01 | 双 Target | 源码选择、生成配置、产物及 Map 独立 |
| BUILD-02 | 可移植边界 | Core/Stack 不含 SDK、RTOS 或 Platform 私有头文件 |
| WDG-01 | EVB 策略 | 看门狗关闭仅由样板策略显式触发 |

M0 不实现完整 CAN、UDS、Fee、NvM 或 BCM 驱动。涉及 SDK 和真实硬件的验收必须在可用环境执行；无法执行时标记“未验证”，不得虚报通过。

## 16. 相对当前架构的关键变化

| 项目 | 当前/旧方案 | V1.0 |
| --- | --- | --- |
| 时基 | LPIT 独立计时，SysTick 唤醒 | SysTick 默认计时，LPIT 按需 |
| 精度 | 倾向统一高精度 | 默认 32 位毫秒；可选高精度 |
| 调度 | 简单心跳，规划 Deadline | 周期任务 + 事件，有界执行 |
| RTOS | 静态任务 + 固定延迟 | 统一 Runtime Task + 有界通知等待 |
| 协议 | 规划在 Services | 独立纯 C Stack |
| 外部器件 | 规划不独立 | Drivers + I/O 后端 |
| 业务信号 | 未形成统一接口 | 轻量 Signal Service |
| Host | 单一周期测试 | 第一阶段正式 Host 目标 |
| 构建 | Keil 工程生成 | 保留 Keil，逐步共享 Manifest |
| 配置 | Kconfig + 静态表规划 | Kconfig + 按需生成数据配置 |
| 旧代码 | 可能一次性全面改造 | 先评估、复用、适配，按需求重构 |

## 17. 风险、验证边界和实施纪律

| 风险 | 对策 |
| --- | --- |
| SysTick 在长时间屏蔽中断或 Flash 阻塞时丢 Tick | 实测最坏场景，必要时恢复独立时基 |
| FreeRTOS 与裸机初始化时间语义不一致 | 定义时钟起点，在 Runtime 就绪后初始化期限 |
| 亚毫秒 STmin 与 Tick 分辨率冲突 | 按需引入硬件时间和唤醒，实际测量 TX 时序 |
| ISR 队列并发或丢唤醒 | 验证生产者数量、内存顺序、优先级和等待竞争 |
| 单 Runtime Task 遇到耗时阻塞 | 约束单轮预算、实测 WCET，必要时拆分任务 |
| Flash 掉电或硬件阻塞 | 注入式 Host 测试 + EVB 真实擦写测试 |
| 旧协议许可证及安全缺陷 | 逐模块审核，保留来源，按测试结果迁移 |
| 生成工具过早复杂化 | 静态表优先，出现复用需求再增加生成器 |
| 量产安全与诊断合规 | 产品级安全分析及协议验收；本架构本身不构成认证 |

## 18. 参考基线与结论

当前仓库参考文件：

- [架构设计](https://github.com/binbinqb/guiyuan-ecu/blob/420c588a1b34a0969719201837fdb872ece0fe81/docs/architecture.md)
- [配置设计](https://github.com/binbinqb/guiyuan-ecu/blob/420c588a1b34a0969719201837fdb872ece0fe81/docs/configuration.md)
- [台架记录](https://github.com/binbinqb/guiyuan-ecu/blob/420c588a1b34a0969719201837fdb872ece0fe81/docs/bench.md)
- [仓库规则](https://github.com/binbinqb/guiyuan-ecu/blob/420c588a1b34a0969719201837fdb872ece0fe81/AGENTS.md)

本规范基于上述提交和前期讨论整理，不是对实际重构结果的验证报告。SDK 行为、旧代码实现、目标平台测试以及产品级时序预算仍需进一步确认。

归元 ECU 应做到：像裸机程序一样简单，具备 FreeRTOS 的扩展能力，吸收 Zephyr 的配置裁剪与 AUTOSAR 的分层思想，同时保持独立可移植的产品业务和可验证的工程实现。优先完成一个完整功能闭环，再增加实际需要的模块。
