# 归元 ECU — MCU System HAL V1.0 详细设计与定版规范

| 项目 | 内容 |
|---|---|
| 版本 | V1.0 设计基线（待实现及验收，不代表发布完成） |
| 日期 | 2026-12-02 |
| 适用平台 | CVM0146 / BareMetal / FreeRTOS / Host PC-SIL |
| 源码基线 | `binbinqb/guiyuan-ecu`，main 提交 `b09c30af4ce0e3571931bc210acfa6ee87da3254` |
| 关联文档 | `Guiyuan_ECU_V1.0_Architecture.md`、`Guiyuan_ECU_CAN_Power_Design_V1.0.md`、`Guiyuan_ECU_HAL_GPIO_Design_V1.0.md` |
| 参考输入 | 用户提供的 `hal_cmu.h`、`hal_cmu_cvm014x.c`、`hal_cmu_cmd.c` |
| 文档目的 | 统一 MCU 基础系统的资源所有权、接口契约、初始化顺序、复位、故障处理、休眠与唤醒；指导 Codex 分阶段实施 |

> 本规范基于已有代码和双方讨论制定。代码段是拟定接口或伪代码，不是已编译的交付实现。尚未核实完整 CVM0146 SDK / 芯片参考手册，故不填造寄存器位宽、低功耗模式、ECC/FCCU 路由或 RTC 保持等参数。已有正确设计保持不变；涉及具体接口变更时同步迁移调用者。本文统一基础系统契约，细化并覆盖早期文档中关于 Clock、CMU、Reset、Power、时基与 Runtime 的相冲突建议，不改变 CAN/GPIO 已确认的职责边界。

## 目录

1. 设计目标与非目标
2. 架构、依赖和资源所有权
3. 目录、配置与构建规则
4. 公共接口与生命周期规范
5. HAL Clock
6. HAL CMU
7. HAL Reset 与 Startup / Boot 交接
8. HAL CPU 与 HAL IRQ
9. HAL Timer、Core Time 与 HAL SysTick
10. HAL RTC
11. HAL WDG
12. HAL Power
13. HAL Flash 与存储约束
14. FCCU、ECC、电压与 CPU Fault
15. 系统启动、休眠、唤醒、故障和复位流程
16. 与外设 HAL 及上层服务的契约
17. BareMetal、FreeRTOS、Host 与 Shell
18. 现有代码审查、实施路线与迁移
19. 联合验收与发布标准
20. Codex 执行约束及待确认事项

---

## 1. 设计目标与非目标

### 1.1 核心决策

| 编号 | 决策 |
|---|---|
| D01 | MCU System HAL 是逻辑分组，不创建 `system_hal.c` 大一统框架或新的中间转发层。 |
| D02 | Clock 与 CMU 联合设计、独立接口、共同验证；Clock 唯一持有时钟树配置权，CMU 只监测。 |
| D03 | Reset 早期捕获复位证据；硬件复位不等于软件设备重新初始化。 |
| D04 | HAL Power 负责 MCU 低功耗硬件过程；Power Manager 负责 ECU 电源策略。 |
| D05 | WDG 硬件操作与 Watchdog Manager 软件健康判定分离；不把关闭看门狗作为量产默认策略。 |
| D06 | 硬件自由运行计数为权威时基；SysTick 只承担调度节拍；毫秒统一使用 `time_ms_t`。 |
| D07 | BareMetal / FreeRTOS 共用设备接口，OS 差异收敛到 ports；Host 使用确定性的虚拟硬件。 |
| D08 | 保留静态 C 配置、Kconfig/SCons 裁剪、模块自带 Shell、统一 `hal_status_t`。 |
| D09 | 单例硬件采用普通函数和静态状态；多实例硬件按需采用设备对象，不强制 Ops。 |
| D10 | Clock、IRQ、Reset 等资源 ID 可由平台定义，不强行统一不同 MCU 的时钟树和寄存器结构。 |
| D11 | 所有影响时钟、复位、休眠的跨模块变更必须由明确的所有者协调；底层资源不反向调用业务。 |
| D12 | 支持故障可观测性、有限等待和可验证恢复；不把软件状态清零当作硬件恢复成功。 |

### 1.2 版本范围

- S1 核心：Clock、CMU、Reset、IRQ、CPU，完善已有实现并接入启动流程。
- S2 时间：Timer、Core Time、SysTick，RTC 或低功耗计数资源按硬件能力接入。
- S3 监督与存储：WDG、Flash 基础操作契约；FCCU/ECC/CPU Fault 按实际硬件能力实施。
- S4 Power：低功耗模式、唤醒、保持/复位两条恢复路径，整机联调。
- S5：System HAL V1.0 发布。不能把未通过验证的功能声明为已支持。

暂不引入 DVFS、动态时钟依赖图、引用计数框架、通用设备模型、动态注册、自动休眠策略、完整 AUTOSAR MCAL 或安全认证声明。低功耗所需的受控时钟恢复不属于任意运行时调频。FCCU、RTC、ECC 等如硬件无此能力，应记录不支持或替代资源，而不是创建空壳假实现。

## 2. 架构、依赖和资源所有权

### 2.1 模块关系

```mermaid
flowchart TD
    ECU[ECU Manager / Startup policy] --> BOARD[Board initialization]
    PM[Power Manager] --> RT[Runtime / OS Port]
    RT --> PWR[HAL Power]
    SM[Safety Manager] --> RESET[HAL Reset]
    SM --> CMU[HAL CMU]
    WM[Watchdog Manager] --> WDG[HAL WDG]
    BOARD --> CLK[HAL Clock]
    BOARD --> CMU
    BOARD --> RESET
    PWR --> CLK
    PWR --> CMU
    PWR --> IRQ[HAL IRQ]
    PWR --> CPU[HAL CPU]
    PWR --> RTC[HAL RTC / low-power counter]
    PWR --> WDG
    CMU --> CLK
    CMU --> IRQ
    TIMER[HAL Timer] --> CLK
    TIMER --> IRQ
    RTC --> CLK
    RTC --> IRQ
    WDG --> CLK
    TIME[Core Time] --> TIMER
    RT --> TIME
    RT --> TICK[SysTick / OS Tick]
    PERI[CAN GPIO UART ADC SPI I2C PWM DMA] --> CLK
    PERI --> IRQ
    PERI --> RESET
    FLASH[HAL Flash] --> TIME
    FLASH --> IRQ
```

箭头表示主要调用/资源依赖，非所有物理连线。Startup、SDK 和硬件可有平台特有的必要依赖。Power Manager 通过 Runtime 进行最终睡眠交接；不能在普通应用回调中直接执行深度睡眠。Core Time 与 HAL Power 的时间交接由 Runtime 负责，避免 HAL 反向依赖 Core。

### 2.2 资源所有权

| 资源 | 唯一配置/控制所有者 | 使用者或协调者 |
|---|---|---|
| 晶振、PLL、系统/总线/Flash 分频 | Startup 初始配置、HAL Clock 受控接管 | Board、HAL Power |
| 外设时钟源和门控 | HAL Clock | 单个外设 HAL、Board |
| CMU 通道、监测窗口与门限 | HAL CMU | Board、HAL Power、Safety Manager |
| Reset cause 原始证据 | Startup / Boot 捕获，HAL Reset 只读快照 | ECU Manager、Boot、诊断 |
| 外设模块复位寄存器 | HAL Reset | 对应外设驱动发起并负责恢复 |
| NVIC 与优先级配置 | HAL IRQ | 各驱动负责设备内事件使能/清除 |
| CPU 指令、屏障 | HAL CPU / 平台内核 | Runtime、HAL Power |
| WDG 寄存器 | HAL WDG | Startup/Boot、Watchdog Manager |
| MCU 低功耗模式、唤醒路由、保持 | HAL Power | Runtime、Board |
| 唤醒源自身的事件检测 | GPIO/CAN/CANTRCV/RTC 等驱动 | HAL Power、Power Manager |
| 硬件时间计数器 | HAL Timer 指定实例/通道 | Core Time、ISR 只读时间戳 |
| SysTick | 裸机 Port 或 FreeRTOS Port（二选一） | Runtime |
| Flash 擦写控制 | HAL Flash | Boot、NvM/Fee |
| Flash 等待周期与升降频协调 | HAL Clock / 平台启动代码 | HAL Power |
| 业务安全输出、故障升级与整机休眠条件 | 上层服务 / Board 安全策略 | 不由基础 HAL 决策 |

### 2.3 依赖约束

HAL Clock 不依赖 CMU、CAN、UART；CMU 可依赖 Clock 和 IRQ。Reset 不调用任何外设驱动，外设复位后的软件恢复由该驱动负责。HAL IRQ 不调用 OS 任务服务。HAL Power 可协调基础 HAL，不直接依赖 CanNm、NvM、DBC、IoHwAb 或应用。Core Time 不依赖 FreeRTOS tick；Runtime 不包含平台私有 SDK 头文件。

单个外设可以独占自己的门控；共享上游分频器/总线/振荡源只允许 Board、Clock 及受控低功耗流程变更。无引用计数时必须通过静态资源归属和测试保证不会误关闭共用时钟。

## 3. 目录、配置与构建规则

保持当前工程组织，优先修改原文件，新增模块时再创建目录。下列为目标布局，并非要求一次创建全部文件。

```text
guiyuan-ecu/
├── hal/
│   ├── include/       # 公共接口、公共类型
│   │   ├── hal_comm.h
│   │   ├── hal_clock.h / hal_cmu.h
│   │   ├── hal_reset.h / hal_power.h / hal_wdg.h
│   │   ├── hal_cpu.h / hal_irq.h
│   │   ├── hal_timer.h / hal_systick.h / hal_rtc.h
│   │   ├── hal_flash.h
│   │   └── hal_fccu.h              # 仅硬件能力确认后
│   ├── clock/
│   │   ├── hal_clock_cvm014x.c
│   │   ├── hal_clock_cvm014x.h      # 平台时钟节点/源/配置
│   │   ├── hal_clock_cmd.c
│   │   ├── hal_cmu_cvm014x.c
│   │   └── hal_cmu_cmd.c
│   ├── rst/ / irq/ / power/ / wdg/
│   ├── timer/ / tick/ / rtc/ / flash/
│   └── fccu/                      # 按需
├── platform/
│   ├── cvm0146/                    # 保留现有 cpu.c、soc.c 等
│   ├── host/                      # 虚拟硬件，具体位置沿用现有构建
│   └── boards/cvm0146_evb/
│       ├── board.c / board.h
│       ├── cfg_clock.c / cfg_clock.h
│       ├── cfg_cmu.c / cfg_cmu.h
│       ├── cfg_irq.c / cfg_irq.h
│       ├── cfg_power.c / cfg_power.h
│       ├── cfg_wdg.c / cfg_wdg.h
│       ├── cfg_timer.c / cfg_timer.h
│       └── cfg_rtc.c / cfg_rtc.h    # 按需
├── core/                          # time、periodic、runtime 公共契约
├── ports/baremetal/ / freertos/ / host/
├── services/                      # ECU/Power/Watchdog/Safety 管理
├── project/                       # defconfig、链接脚本、产品配置
├── tests/
└── docs/
```

- C 源码的板级配置表应为 `const`，运行时状态独立存储；不用 YAML/生成器替代已有简单表，除非实际项目需要。
- 统一以 Kconfig 控制模块和 Shell 命令，SCons 根据配置选择唯一平台实现。Host 不链接厂商 SDK；FreeRTOS 的 SysTick_Handler 不得与裸机版本重复定义。
- 公共头文件不引入 CVM014x SDK / CMSIS / FreeRTOS 头文件。平台专属类型可通过平台内部头文件提供，避免通过整数 ID 隐藏不兼容的跨平台语义。
- 保留现有 `platform/cvm0146/cpu.c` 路径，除非构建组织确实需要迁移，不为了目录美观搬文件。
- 如果模块被裁剪，调用者同时裁剪或显式获得 NOT_SUPPORTED，不能用空函数返回 HAL_OK 伪装成功。

## 4. 公共接口与生命周期规范

### 4.1 状态、错误、上下文

沿用 `hal_comm.h` 的 `hal_status_t`。失败接口返回明确错误，输出参数在成功时才有效；频率等数值查询失败时可统一置零，但调用者不得把零视为正常结果。新增错误码须查重并同步文档；不得用 assert 替代可恢复错误。

| 状态 | 含义 |
|---|---|
| UNINIT | 尚未建立有效配置/句柄 |
| STOPPED | 已配置，硬件功能未运行 |
| RUNNING | 已运行，硬件状态符合契约 |
| FAULT | 发生错误，可能仍运行或已停；具体模块必须明确 |

不强制每个模块都定义这四个枚举，只要求对应生命周期可解释。重复 init 不应清除故障证据或重启运行硬件。Stop、Clear、Start、Reset 分别定义，不隐式执行其他操作。需要重新配置时必须先进入受控状态；不承诺通用 rollback，硬件部分成功时必须报告状态和恢复路径。

### 4.2 执行上下文

| 接口类型 | 允许上下文 |
|---|---|
| Init、Configure、Start/Stop、Clock/Power 切换 | Board / 单一控制任务，非 ISR |
| IRQ 保存/恢复、原始计数、硬件事件锁存 | ISR 或主上下文，按平台契约 |
| 状态查询 | 默认任务/主循环；ISR 安全者单独说明 |
| ISR callback | 有界、不阻塞、不调用 Flash/I²C/Shell，不直接调用不安全 OS API |
| Shell 修改命令 | 受控 EVB 调试，不与正常运行并发变更资源 |

任何等待硬件就绪、PLL lock、Flash busy、WDG 更新均必须具有有界失败路径。启动时公共时基尚不可用，可用经过硬件/最慢时钟条件验证的有界启动等待机制；不能依赖尚未初始化的 Timer 或 SysTick。

## 5. HAL Clock

### 5.1 定位与当前基础

已有 `hal_clock_cvm014x.c` 采用静态 ClockDrv 对象、能力映射表和 `cfg_clock`，无需重新实现框架。保留 `CAP_RO`、`CAP_SCG_DIV`、`CAP_SRC`、`CAP_SRC_DIV`、`CAP_GATE` 与错误阶段记录。`CAP_BAD` 或未映射项必须明确拒绝，不让零初始化的未填表项被误当作合法只读节点。

当前代码目标（不是实测结果）：SOSC 16 MHz、FIRC 48 MHz、SIRC 8 MHz、PLL/CORE/SYS 120 MHz、APB 60 MHz、PLL_DIV2 60 MHz、UART/SPI/I2C 60 MHz、ADC0/1 30 MHz。CAN 当前驱动使用 APB 频率，实际控制器功能时钟、Flash 等待周期和各节点允许范围须查 SDK/手册。

`PLL_DIV2` 是第二路分频输出节点名称，不必然是除 2。避免把 CVM0146 的 `PDB`、`PWMLITE`、`SOSC` 等节点强制纳入所有 MCU 的公共枚举。

### 5.2 公共 API 与平台配置

```c
/* hal_clock.h：建议最终签名；迁移时可暂保留现有 hal_clock_name_t */
typedef uint16_t hal_clock_id_t;
hal_status_t hal_clock_init(void);
hal_status_t hal_clock_cfg_apply(void);
hal_status_t hal_clock_enable(hal_clock_id_t id, uint32_t *freq_hz);
hal_status_t hal_clock_disable(hal_clock_id_t id);
hal_status_t hal_clock_get_freq(hal_clock_id_t id, uint32_t *freq_hz);
hal_status_t hal_clock_is_enabled(hal_clock_id_t id, bool *enabled);
hal_status_t hal_clock_get_last_error(hal_clock_err_t *error);
```

`hal_clock_err_t` 沿用当前 stage/name/item 信息，增加实际状态码/期望频率/读回频率仅在确有诊断需求时。last_error 定义为最近一次失败记录，成功不清历史；若需要清除，提供明确调试操作。现有返回内部静态指针的接口可先保留，后续快照接口必须同步调用者，避免并发读到撕裂状态。

`hal_clock_configure(name, src, div, enable)` 保留在平台/受控 Board 配置路径。普通 HAL 消费者只能查询或申请自身独占门控。`enable` 不改变正在运行的时钟源或分频；若硬件必须重新配置才能打开，则限于已停止且独占的节点。

```c
/* 平台配置结构，示例字段 */
typedef struct {
    hal_clock_name_t name;
    hal_clock_source_t source;
    uint32_t div;
    uint32_t expected_hz;  /* 0：无精确标称频率检查，不等于可忽略合法性 */
    bool boot_enable;
} hal_clock_cfg_item_t;
```

有配置项即表示已配置，`boot_enable` 表示启动时是否开启，`enabled` 是实时硬件门控状态。运行时 enable 不应因 boot_enable=false 而被拒绝。被门控关闭的节点频率查询返回 NOT_READY；频率与门控查询是两个不同概念。`get_freq` 返回从寄存器和标称时钟参数推导的频率，不是实测物理频率。

### 5.3 应用时钟树

保留 SystemInit 对基础时钟树的初始所有权；明确 Startup 何时释放控制。将板级晶振/目标频率配置集中管理，确保厂商 SystemInit 与 HAL Clock 的期望值一致。不能仅移动常量却继续让厂商启动配置使用不同值。

应用配置前做全表预检：合法 ID、重复节点、source/div 能力、父节点依赖、目标门限、共享资源。配置顺序先源/分频再外设；读回不仅判断非零，还比对允许范围/期望值。原实现 `ensure_div_source()` 自动按 1 分频补开上游节点可能改变预期频率；移除该隐式策略，明确报依赖错误，或使用已验证的显式板级配置，而不是猜测分频。

配置途中失败不能宣称全部成功。保存失败节点和阶段；不默认回滚到未知原状态。Board 决定是否停止启动或执行明确的安全启动方案。与 GPIO 单引脚降级不同，基础系统时钟错误可能影响所有模块，不应无条件继续启动。

### 5.4 运行时及低功耗恢复

V1.0 固定 RUN 时钟，禁止普通运行任务修改共享父节点。HAL Power 后续可通过受控 RUN/LOW_POWER 配置过程协调 Clock、CMU、WDG、Flash、计数器和外设。恢复接口必须能从实际硬件状态重建，而不能仅因 `s_inited=true` 跳过恢复。升频前满足 Flash 等待周期、电源模式和 PLL 锁定等约束；降频后才能按硬件要求降低等待周期。具体顺序必须依据芯片手册，不能照搬其他 MCU。

若时钟切换失败，禁止恢复正常业务通信；使用芯片已确认的备用时钟/硬件保护路径，或进入安全故障处理。不得假设严重 PLL 故障时软件一定可运行。

### 5.5 Shell 与验收

保留 `clock`、`clock list/get/diag`；`clock tree` 和 `clock health` 按需要实现。现有 `clock cfg` 只用于受控调试，禁止在线修改 UART2 Shell 时钟、权威时间源或正在监测的共享父节点。未知 source、name、非法数值及尾随字符必须拒绝。验证配置错误不写寄存器、父时钟缺失明确失败、回读与实际外部测量区分、门控开关不改变分频、重复 init 无副作用。

## 6. HAL CMU

### 6.1 与 Clock 的协作

用户提供的 CMU 源码已有 PLL/FIRC/SOSC 三通道，参考源为 SIRC，使用 `hal_clock_enable()` 与 `hal_clock_get_freq()`，每通道一个 CmuDrv 对象；无需另建 ClockDrv。保留 `cfg_cmu` 和独立 Shell。CMU 通道 ID 可在平台定义，不能要求其他 MCU 同样具有三个通道。

监测对象、参考源、门控均需确认存在且稳定。CMU 门限基于已验证的设计标称频率；不能因当前时钟异常而自动重新学习为正常值。SIRC 的误差及共同漂移会影响比值监测；不能宣称 CMU 可测出绝对频率或覆盖所有时钟故障。

### 6.2 接口与运行状态

```c
typedef enum {
    HAL_CMU_EVENT_POLL = 0,  /* 只监测、轮询硬件标志 */
    HAL_CMU_EVENT_INT,
    HAL_CMU_EVENT_RESET
} hal_cmu_event_t;
#define HAL_CMU_FAULT_NONE 0U
#define HAL_CMU_FAULT_HIGH 1U
#define HAL_CMU_FAULT_LOW  2U

typedef void (*hal_cmu_cb_t)(hal_cmu_ch_t ch, uint32_t flags);

typedef struct {
    bool configured;
    bool running;
    hal_cmu_event_t event;
    uint32_t mon_hz, ref_hz;
    uint32_t ref_cnt, high_th, low_th;
    uint32_t fault_flags;
    uint32_t fault_count;
} hal_cmu_status_t;

hal_status_t hal_cmu_init(void);
hal_status_t hal_cmu_start(hal_cmu_ch_t ch);
hal_status_t hal_cmu_stop(hal_cmu_ch_t ch);
hal_status_t hal_cmu_clear(hal_cmu_ch_t ch);
hal_status_t hal_cmu_get_status(hal_cmu_ch_t ch, hal_cmu_status_t *status);
hal_status_t hal_cmu_is_fault(hal_cmu_ch_t ch, bool *high, bool *low, bool *fault);
```

使用 running 与 fault_flags 分离，避免轮询模式故障已锁存却仍运行时只能标记为 FAULT。原 `OFF` 可作为迁移别名；不改变配置表动作实际含义。故障回调传位图，保留同时偏高/偏低的证据。故障次数定义为软件捕获的事件/锁存次数，不代表硬件实际发生的全部频率越界次数。

- init：先全表检查再配置，重复 init 不清历史。boot_enable=false 的通道若允许后续 start，必须先有合法配置；没有配置的通道返回 NOT_INIT。禁止非法通道/重复 ID/非法动作被默默忽略。
- start：仅启动已配置且参考源有效的通道；如已有未处理故障，应按明确策略拒绝，不能隐式清除故障。
- stop：停止监测，保留故障锁存，不关共享时钟。
- clear：仅清指定通道硬件和软件故障标志，不自动 start，不清累计故障计数；需保护与 ISR 的竞争，不能误吞并发新事件。
- query：未配置返回 NOT_INIT，POLL 模式必须读取硬件标志（需确认 OFF 动作时硬件仍产生可读标志）。INT 模式读软件锁存并按硬件要求补读未处理标志。查询不隐式清除。

### 6.3 门限算法

保留原代码自动计算门限的思想。设被监测标称频率 fm、参考标称频率 fr、参考计数窗口 R、允许偏差 p%，理想计数 N=fm×R/fr，窗口时长 R/fr。现有源码的算法为：

```text
high = truncate(N × (100+p)/100 + 6)
low  = truncate(N × (100-p)/100 - 6)
```

±6 来自上传源码注释所称 SDK 例程补偿，尚未独立核实。整数化建议使用检查过乘积范围的 `uint64_t`，分别计算有理数并采用经 SDK 验证的舍入规则；不要先整数化 N 后再乘偏差导致精度损失。必须检查 ref_hz>0、ref_cnt 合法、乘法不溢出、下限非负、上下限有序、门限不超寄存器位宽。`ref_cnt=0` 是否代表默认窗口必须统一文档，不得隐式接受其他非法参数。

示例：R=5000、fr=8MHz、p=10%，按当前算法（仅理论，不是量产配置）：

| 通道 | 标称频率 | 理想计数 | 下限 | 上限 |
|---|---:|---:|---:|---:|
| PLL | 120 MHz | 75000 | 67494 | 82506 |
| FIRC | 48 MHz | 30000 | 26994 | 33006 |
| SOSC | 16 MHz | 10000 | 8994 | 11006 |

窗口 625 μs 不等于最终检测反应时间，实际硬件窗口、同步延迟、事件滤波及复位延迟须验证。±10% 只用于示例，量产阈值由时钟误差、温度、芯片监测机制、安全需求和测试共同确定。若寄存器最大值小于示例计数，必须调整合法窗口，不得截断写入。

### 6.4 IRQ 与故障处理

初始化顺序：获取门控并确认寄存器可访问 → 禁止 IRQ → 停止监测 → 配置门限与动作 → 记录/处理旧故障证据并清硬件和 NVIC pending → 建立软件上下文 → 使能 IRQ → 启动监测。先判断通道及 inited，再访问数组和 SDK 对象。Start/Stop/Clear 与 ISR 的状态更新需短临界区；不能用 volatile 代替同步。

INT 模式沿用“锁存后停监测防止中断风暴”的原设计，但必须验证停监测期间的安全覆盖及重新启动策略。ISR 先采集高/低标志、按硬件规定停监测和清标志、OR 锁存故障、更新运行状态，然后通知用户。无有效故障的伪中断不得伪造低频故障。回调不执行日志输出或直接切换时钟。若硬件支持 RESET，配置前确保阈值有效、时钟稳定、下次启动可捕获复位来源。硬件复位不能依赖软件回调完成。

### 6.5 Clock/CMU 联合验证

对于监测中的父时钟变更，必须先由 Board/HAL Power 暂停受影响且允许暂停的监测通道；Clock 不反向调用 CMU。恢复时先验证时钟，再核对或重新计算门限，清理仅由受控切换产生且已记录的标志，恢复原先要求运行的通道。不能清除真实未处理故障。若唤醒后配置寄存器丢失，需要明确重配路径，不能仅 start 旧软件状态。

保留 `cmu`、`cmu list/status/diag` 和受控的 start/stop/clear。未知通道必须报参数错，不能默认 PLL。状态应标记 UNINIT/STOPPED/RUNNING、故障位、动作、门限；频率查询失败显示 UNKNOWN，不能显示健康。

## 7. HAL Reset 与 Startup / Boot 交接

### 7.1 复位证据与接口

保留现有 `hal_reset_cause_t`、`hal_reset_module_t`、ResetDrv 对象和主原因优先级。源码已映射 POR、LVR、STDBY_EXIT、PIN、WDG、LOCKUP、PLL_LOSS、CMUP/CMUF/CMUS、FCCU、SYS、FLS_INITIAL、MDMAP 等原因；这是代码中的支持声明，并非已通过每一种复位的台架测试。优先级只用于显示主原因，不代表事件发生顺序。

```c
typedef struct {
    uint32_t cause_mask;        /* 全部捕获的规范化复位标志 */
    hal_reset_cause_t primary_cause;
} hal_reset_info_t;

hal_status_t hal_reset_init(void);
hal_reset_cause_t hal_reset_get_cause(void);
hal_status_t hal_reset_get_info(hal_reset_info_t *info);
hal_status_t hal_reset_is_caused(hal_reset_cause_t cause, bool *caused);
const char *hal_reset_cause_str(hal_reset_cause_t cause);
hal_status_t hal_reset_clear_cause(void);
void hal_reset_system(void);
hal_status_t hal_reset_module(hal_reset_module_t module);
```

捕获原始复位标志的时刻必须早于任何可能清除这些标志的 Startup、ResetDrv_Configure 或 Boot 操作。现有源码先 Configure 再读取，需要核查 SDK 语义；若存在证据丢失风险，调整捕获顺序或在 Startup 中建立早期快照。若使用 no-init RAM 保存，必须验证启动清零规则和保持能力，并使用有效标记与完整性校验，避免冷启动残留数据被当作真实原因。

`hal_reset_init()` 绑定并导入本次启动快照，重复调用幂等。`clear_cause()` 清硬件 sticky 标志，不修改已捕获的本次启动快照；仅在证据已交接后由明确所有者调用。主原因 UNKNOWN 不表示没有故障。位图容量必须覆盖枚举数量，并在编译期检查。Reset 模块和时钟 ID 不假定数值相同。

### 7.2 Boot / APP 约束

Boot 和 APP 使用同一 MCU，但各自编译、初始化。交接时明确以下内容：复位证据及其有效性、实际时钟状态、WDG 配置及剩余服务期限（可知时）、IRQ/VTOR、DMA 及外设状态、RAM 使用与启动原因。Boot 直接跳转 APP 不等同于硬件复位。APP 不应依赖 Boot 已正确配置所有资源；双方约定恢复到确定状态或由 APP 重新验证并接管。

如 Boot 需先清硬件复位标志，必须通过双方约定的可信交接结构传递快照；不为此临时改变现有 AB Flash 分区。具体交接 ABI 与 Boot 设计另行确认。软件复位请求原因（例如升级/诊断）与硬件复位标志是不同概念，若需保存前者，由上层采用受控保持区/存储机制记录，不在 HAL Reset 隐式写 Flash。

### 7.3 外设复位和系统复位

`hal_reset_module()` 只执行硬件复位，不清除外设软件队列、不恢复时钟、不中途发业务回调。调用者负责停止请求、取消未完成事务、屏蔽中断和 DMA、确认安全状态、执行硬件复位、恢复门控和配置、重建软件上下文并确认成功。不得由 Shell 随意复位正在被业务使用的外设；尤其不允许无保护地复位 Flash 或关键时钟/系统资源。

系统复位接口成功时不返回（平台实现遵循 SDK/CMSIS）；正常关机/诊断复位由上层先协调业务及持久化，紧急硬件复位不等待这些操作。复位 API 不承诺保存故障记录。若 SDK 无法报告模块复位完成，HAL_OK 只能定义为请求已执行，调用者验证外设重初始化；不得声称硬件已恢复。

## 8. HAL CPU 与 HAL IRQ

### 8.1 CPU 基础操作

保留现有 `cpu_wait_for_interrupt()`，没有必要立即重命名所有调用者。可在确有调用需求时补充统一 `hal_cpu_wfi/wfe/sev`、必要的 DSB/ISB 等操作。CPU 负责执行内核指令，不决定 MCU 电源模式，不配置 NVIC，也不提供软件调度策略。HAL Power 按芯片要求协调内核低功耗位与系统电源寄存器；不能仅执行 WFI 就宣称进入 STOP。

### 8.2 IRQ 接口与静态配置

```c
/* 沿用现有接口 */
void hal_irq_init(void);
typedef uint32_t hal_irq_state_t;
hal_irq_state_t hal_irq_save(void);
void hal_irq_restore(hal_irq_state_t state);
void hal_irq_critical_enter(void);
void hal_irq_critical_exit(void);
void hal_irq_enable(uint16_t irqn);
void hal_irq_disable(uint16_t irqn);
void hal_irq_clear_pending(uint16_t irqn);
```

当前实现已加入 PRIMASK 保存/恢复，修正了早期退出临界区无条件开中断的问题。优先使用显式 save/restore 令牌，严格 LIFO 配对；嵌套兼容接口保留并测试。PRIMASK 屏蔽普通可屏蔽中断，不屏蔽 NMI/HardFault，不能用来保护会被 NMI 修改的状态。临界区应极短，不允许阻塞 I²C、Flash 擦写、等待 RTOS 对象或打印 Shell。

区分 `hal_irq_id_t` 逻辑配置 ID 和当前 enable/disable 接收的原始 IRQn。平台实现可用 SDK IRQn，公共配置表由平台映射并校验。不要把逻辑枚举直接当 NVIC 号。检查所有实际中断源：CAN 各 MB 分组/FIFO、CMU、GPIO、Timer、RTC、DMA、WDG 等；只在硬件有相应 IRQ 时配置。检查重复 ID、非法范围、实际优先级位宽与分组，避免数组越界。IRQ init 仅建立优先级环境，不全局打开未准备好的外设 IRQ。

### 8.3 ISR 与 FreeRTOS

每个驱动 ISR 只处理自身硬件事件，先完成硬件确认/清除与软件状态发布，再通知 Runtime。IRQ/HAL 不依赖 FreeRTOS；需要任务通知时走 OS Port，且只在允许调用 FromISR 的优先级范围内使用。高优先级 CMU/CAN 等中断可只写锁存或队列，由任务轮询。裸机和 FreeRTOS 的优先级实际数值按 `__NVIC_PRIO_BITS` 与 FreeRTOSConfig 核对，不能从注释推断。FreeRTOS 的 BASEPRI 临界区不保证阻止所有高优先级 HAL ISR；HAL IRQ 也不能替代任务级互斥锁。

## 9. HAL Timer、Core Time 与 HAL SysTick

### 9.1 时间架构

```text
HAL Clock ──> HAL Timer（自由运行计数器）──> Core Time（单调毫秒）
             HAL SysTick / RTOS Tick ──────> Runtime（调度）
             HAL RTC / 保持计数器 ─────────> 休眠时间恢复
```

权威时间不依赖 SysTick 中断累计。优先选择已验证的独立硬件自由运行计数资源（此前 CVM0146 曾采用 LPIT；须核查当前 SDK、实际时钟域和与其他功能的占用冲突）。Timer 通道用于捕获/比较/周期中断时按需要增加实例 API，不强行把所有定时器功能做成同一设备模型。PWM、ADC 硬件触发等可拥有其专用资源，严禁重新配置权威时基计数器。

### 9.2 原始计数契约

```c
/* 以下为保留给 Core 的专用自由运行资源接口候选 */
typedef struct {
    uint32_t freq_hz;
    uint8_t counter_bits;
} hal_timer_counter_info_t;

hal_status_t hal_timer_timebase_init(void);
hal_status_t hal_timer_timebase_get_info(hal_timer_counter_info_t *info);
uint32_t hal_timer_timebase_raw(void); /* 初始化后无副作用、ISR 可读 */
```

专用 timebase 由板级配置绑定到实际 Timer 通道。统一返回递增计数（硬件递减则平台归一化），以声明位宽回绕；频率为实际配置计算值，不要求恰好 1 MHz。原始读取必须一致、无清标志/停计数等副作用，若硬件需要特殊锁存操作则保证 ISR 并发安全。初始化失败时不允许 Core 使用该资源。读计数时不能依赖 SysTick 或 FreeRTOS API。

计数宽度 W、频率 F 对应回绕时间 2^W/F。必须保证 Core 两次更新的最大实际间隔严格小于完整回绕周期，工程上建议再留足余量。例：32 bit、1 MHz 时约 4294.967 s；32 bit、60 MHz 时约 71.583 s。阻塞 Flash 擦除、关中断、调试暂停、深度休眠都可能影响约束，不能靠软件 64 位变量自动补偿多次硬件回绕。

### 9.3 Core Time

```c
typedef uint32_t time_ms_t;
hal_status_t time_init(void);
void time_update(void);         /* 唯一 Runtime 写入上下文 */
time_ms_t time_now_ms(void);    /* 已发布的一致快照 */
```

Core 以无符号模差处理回绕，并累积换算余数；例如 32 位计数时 `delta = (uint32_t)(raw - prev_raw)`，较窄计数器需要按位宽掩码。用经范围验证的 64 位中间值计算 `scaled = delta * 1000 + remainder`，`ms += scaled / freq_hz`，`remainder = scaled % freq_hz`。发布快照时确保目标平台读写一致性；不能让 ISR 同时修改累积器。

所有公共毫秒接口统一 `time_ms_t`，原始时间戳另用 raw 类型和明确的频率/计数域。ISR 需要准确接收时间时读取原始计数，Core/上层用有效的时间锚点转换；不能把周期更新的毫秒快照冒充精确事件时刻。原始时间戳有效年龄、最大换算窗口和低功耗 epoch 变化必须有明确定义。CAN/GPIO 等队列若跨时钟域重建，需先消费、失效或带 epoch 标识，不能将休眠前 raw 与唤醒后重置计数直接相减。

毫秒时间自然回绕约 49.71 天。期限比较采用无符号模运算并限制有效跨度，统一 `TIME_MAX_SPAN_MS <= 0x7FFFFFFF`（可按项目进一步收紧）；周期、超时、截止期限和事件年龄必须在有效跨度内。无符号 elapsed 也需要约束实际经过时间不超过完整回绕，不能无条件判断任意历史时间。沿用 `core/periodic.c` 的绝对期限思想，明确超期时跳过/补一次等策略，避免无限追赶。

### 9.4 SysTick 与延时

裸机 SysTick 负责唤醒和调度提示；FreeRTOS 独占其 RTOS tick，禁止重复 handler。当前裸机 `SysTick_Config(core_clock_hz / (1000U * period_ms))` 对 period_ms!=1 错误。正确周期计数为 `(uint64_t)core_hz * period_ms / 1000`，必须验证非零、舍入误差及 24 位 reload 范围（计数次数 1..2^24），不能截断。若首版仅支持 1 ms，直接拒绝其他值比隐式错误更好。当前 FreeRTOS `xTaskGetTickCount()` 只有在 1000Hz 下可直接视为 ms，且普通 API 不应在 ISR 使用。迁移所有权威时间调用到 Core Time，原 `hal_systick_ms/elapsed` 可在兼容期转发到公共时间契约或明确删除，不能维护第二套权威时基。

短微秒忙等待由 Timer/CPU 平台能力实现（DWT 若实际支持且启用），检查乘法溢出、时钟频率变化、回绕与低功耗停止；不重置共享 DWT CYCCNT。毫秒任务等待由 Runtime/OS Port 实现，非 ISR，明确 tick 量化及最小等待语义；启动阶段不能调用尚未启动的 RTOS 调度。`hal_systick_delay_*` 迁移时逐一检查调用场景，禁止把硬件稳定等待直接替换成精度不确定的任务延时。

### 9.5 休眠时间连续性

Power Manager 决定业务是否需要跨休眠的期限；HAL Power 记录 MCU 的保持/唤醒事实，Runtime 与 Core Time 协调时间恢复。休眠前最后一次采样和恢复后第一次采样必须避免重复累计。如果权威计数器在休眠期间继续运行且未超回绕约束，可继续差值计算；若停止，则使用经过验证的低功耗计数器/RTC 补偿真实间隔并重建 raw 锚点。没有可靠时间来源时，明确报告 elapsed 未知，重新初始化相关期限或由上层执行安全恢复，不伪造时间连续性。复位型唤醒默认建立新的单调时间 epoch，除非持久时间方案已经单独验证。

## 10. HAL RTC

RTC 独立于 Core 单调时间；提供保持计数、日历（若硬件具备）和定时唤醒（若硬件具备）。不为了日历接口强行使用一个不支持日历的计数器。先核实 CVM0146 实际 RTC/低功耗 Timer、时钟源精度、供电域、保持位宽、读一致性、Alarm/Wakeup 路由及溢出行为。

```c
/* 仅在实际资源确认后定义类型并实施 */
hal_status_t hal_rtc_init(void);
hal_status_t hal_rtc_get_counter(uint32_t *raw);
hal_status_t hal_rtc_get_counter_freq(uint32_t *freq_hz);
hal_status_t hal_rtc_set_alarm(uint32_t deadline_raw);
hal_status_t hal_rtc_cancel_alarm(void);
hal_status_t hal_rtc_get_alarm_flag(bool *pending);
hal_status_t hal_rtc_clear_alarm_flag(void);
```

Alarm 使用硬件计数域和明确的可编程跨度，不能直接传入 Core 毫秒；若资源位宽不同，以平台能力调整类型。若日历可调，禁止把用户调整的日历直接当作不回退的休眠计数。RTC 只配置自身事件，HAL Power 配置 MCU 唤醒路径。定时唤醒不应重复占用已有 Alarm 资源；静态分配或明确仲裁。不支持保持时间时可提供明确的替代计数源，未验证前不声明支持。

## 11. HAL WDG

### 11.1 职责与接口

当前 `platform/cvm0146/soc.c` 仅有 `soc_disable_watchdog()`，Board 启动时调用它。其实现检查 enable 和 updateEnable，并读回确认关闭结果。EVB 可配置允许关闭，正式产品应由 WDG 配置与监督策略决定；不允许默认无条件关闭已启用或锁定的看门狗。

```c
typedef struct {
    bool enabled;
    bool update_allowed;
    bool window_enabled;
    uint32_t timeout_ms;
    uint32_t window_ms; /* 具体含义由平台契约定义 */
} hal_wdg_status_t;

hal_status_t hal_wdg_init(void);
hal_status_t hal_wdg_start(void);
hal_status_t hal_wdg_refresh(void);
hal_status_t hal_wdg_get_status(hal_wdg_status_t *status);
```

板级 `cfg_wdg` 记录时钟源、超时/窗口、低功耗和调试行为、更新/锁定策略。WDG 实际时钟及分频决定超时，配置时校验 SDK 可表示范围和误差；窗口模式过早喂狗也可能触发故障。若硬件不支持 stop、更新或读某个状态，不提供假成功。调试关闭函数仅在显式 EVB 配置允许且硬件可更新时执行；后续迁移 `soc_disable_watchdog()` 至 WDG 所有权下，保留必要的早期 Startup 行为。

### 11.2 与其他模块的合同

- Watchdog Manager 决定健康条件与刷新时机，HAL WDG 只执行刷新序列；不在 SysTick ISR/空闲循环无条件喂狗。
- 启动时 WDG 已运行的情况优先考虑：不能等全部 HAL 初始化才处理；Boot 与 APP 交接必须保证期限和窗口合法。
- Power：休眠期间 WDG 是否继续运行、是否允许暂停、唤醒后的服务时间都必须验证；若不能满足，禁止该低功耗模式或设置已验证的 RTC 周期唤醒。不得为了进入休眠偷偷关闭安全监督。
- Clock：变更 WDG 时钟前核算窗口/超时，受控转换；严重时钟故障时不能依赖同一失效时钟域作为唯一监督来源。
- Flash：擦除/编程最大阻塞、RWW 与 ISR 可运行条件必须满足 WDG 期限；不得以 Flash 驱动无条件喂狗掩盖故障。
- Reset：WDG 超时后早期捕获复位原因，由上层决定累计次数及降级。外部看门狗/SBC 独立器件驱动，不塞入 MCU WDG；上层监督可统一协调。

## 12. HAL Power

### 12.1 软件职责

HAL Power 是 MCU 硬件低功耗操作的协调者，不是整机 Power Manager。Power Manager 管理业务 Run Request、CanNm 网络休眠、CanSM 通信状态、NvM 写入、输出安全与唤醒验证；Runtime 负责调度停止与最终睡眠交接；HAL Power 管理 MCU 电源寄存器、时钟/CMU/WDG 受控配合、唤醒路由、RAM 保持与硬件恢复。HAL Power 不依赖这些业务服务的内部头文件。

### 12.2 模式、能力和 API

```c
typedef enum {
    HAL_POWER_RUN = 0,
    HAL_POWER_SLEEP,
    HAL_POWER_STOP,
    HAL_POWER_STANDBY
} hal_power_mode_t;

typedef uint16_t hal_wakeup_id_t;

typedef struct {
    bool supported;
    bool resume_in_place;  /* 若 false，唤醒可能进入复位启动 */
    bool timebase_retained;
} hal_power_mode_info_t;

hal_status_t hal_power_init(void);
hal_status_t hal_power_get_mode(hal_power_mode_t *mode);
hal_status_t hal_power_get_mode_info(hal_power_mode_t mode,
                                    hal_power_mode_info_t *info);
hal_status_t hal_power_enable_wakeup(hal_wakeup_id_t source);
hal_status_t hal_power_disable_wakeup(hal_wakeup_id_t source);
hal_status_t hal_power_get_wakeup_flags(uint32_t *flags);
hal_status_t hal_power_clear_wakeup_flags(uint32_t flags);
hal_status_t hal_power_enter(hal_power_mode_t mode);
```

模式名称为抽象，不代表 CVM0146 已支持相应保持行为。mode_info 仅在硬件能力确认后提供；更复杂的 RAM 保持/唤醒兼容矩阵可保留在板级/平台文档中，不必泛化为运行时框架。32 位 flags 是候选归一化位图，须保证实际源数量可表示；不同平台的 ID 映射独立。唤醒标志需要包含有效性或来源不可知的表示，不能把没有硬件证据当成无唤醒。

`enter(mode)` 仅允许 Runtime 在上层准备完成后调用。RUN 不作为任意改变系统时钟的入口。对保持型模式，HAL_OK 表示硬件进入/等待并在返回时完成规定的基础系统恢复；如果 pending 事件导致未真正进入，返回明确的 BUSY/NOT_READY 或约定状态，不能声称已休眠。具体硬件无法区分实际进入时，记录这种限制。复位型唤醒不保证返回。进入失败时必须恢复到已知 RUN 状态或报告无法恢复，不能继续执行业务。`get_mode` 返回当前可观测硬件状态或约定的软件状态，不伪造睡眠期间观测值。

### 12.3 板级唤醒资源表

`cfg_power` 应描述逻辑唤醒 ID、实际 MCU 唤醒路由、触发极性/边沿、允许模式、必要时钟/保持域、与源驱动的对应关系。实际资源举例（非已核实硬件映射）：KL15/GPIO、CAN 控制器、CAN 收发器 WAKE/INT、RTC Alarm。RS2260 输入通道不是独立硬件唤醒源；仅当有实际外部硬件汇聚至保持域引脚时，才能通过该引脚唤醒。PCA9555/TCA9539 INT 作为 MCU GPIO 唤醒路径时，还需保证芯片供电保持、输入状态与中断清除语义符合硬件设计。

唤醒事件由源驱动与 HAL Power 分工：GPIO/CAN/RTC 等配置本模块事件，HAL Power 配置 MCU 跨电源域路由，Power Manager 验证业务意义。CanNm 只管理网络协议状态，不能在 MCU 已深睡时执行硬件检测。无 NM 的 CAN 网络仍可以硬件唤醒。

### 12.4 低功耗能力矩阵（实施前必填）

| 项目 | SLEEP | STOP | STANDBY |
|---|---|---|---|
| CVM0146 真实模式及进入条件 | 待核实 | 待核实 | 待核实 |
| CPU 返回/复位恢复 | 待核实 | 待核实 | 待核实 |
| RAM、栈、寄存器保持 | 待核实 | 待核实 | 待核实 |
| 系统时钟、PLL、SIRC | 待核实 | 待核实 | 待核实 |
| CMU 各通道能否保持 | 待核实 | 待核实 | 待核实 |
| WDG 运行及锁定行为 | 待核实 | 待核实 | 待核实 |
| Timer、RTC 计数与 Alarm | 待核实 | 待核实 | 待核实 |
| GPIO/CAN 唤醒路由 | 待核实 | 待核实 | 待核实 |
| Flash/DMA/外设保持 | 待核实 | 待核实 | 待核实 |
| 唤醒原因保存与清除规则 | 待核实 | 待核实 | 待核实 |
| 实测电流及唤醒延迟 | 待测 | 待测 | 待测 |

不需要为了完成表格编造参数。只有完成 SDK/参考手册核对、EVB 实测、板级安全约束后才声明模式 supported。目标整机静态电流属于 BCM 产品指标，不能用 MCU 单体低功耗电流替代；应同时考虑收发器、LDO/SBC、上拉电阻与外部器件。

## 13. HAL Flash 与存储约束

HAL Flash 负责硬件读/擦/写、边界和对齐检查、硬件状态、错误和超时；Bootloader 管理分区与升级，NvM/Fee 管理存储策略及掉电一致性。HAL Flash 不理解 APP_A/B、升级回滚、DID 或业务数据。

当前阶段优先确定以下依赖契约，不必因 Clock 定版提前实现完整 Flash 协议：

| 关联资源 | 必须满足的合同 |
|---|---|
| Clock | Flash 工作频率及等待周期符合手册；忙状态下不执行不兼容切换 |
| Timer/Core Time | 超时不依赖擦写期间可能无法服务的 SysTick ISR；若 RWW 限制计数读取代码，须验证 RAM 路径 |
| IRQ/CPU | 擦写期间可执行代码和向量位置必须满足读分区限制；禁止无依据地宣称可并行读写 |
| WDG | 擦写最长时间与服务窗口兼容，不无条件喂狗 |
| Power | Busy 期间上层持有 RUN 请求并拒绝休眠，低功耗最终交接检查不得遗漏新操作 |
| Reset | 复位中断擦写时，HAL 不保证数据完整性；Boot/NvM 负责验证及恢复 |
| Safety/ECC | 如硬件支持，错误与地址信息按实际能力上报，不静默吞掉 |

公共接口候选 `hal_flash_read/erase/program/get_status` 应具有明确地址单位、长度、对齐、操作受理/完成语义和超时。同步或异步按实际 SDK 能力选择；不可在同步 Flash 调用内部依赖等待当前任务自己执行 `time_update()` 才推进的时间快照。必要时使用无副作用原始计数实现有界硬件等待。CVM0146 单 read partition、RAM 执行、Flash 擦写具体行为仍需结合厂商资料确认，不在本文重新制定 AB 分区。

## 14. FCCU、ECC、电压与 CPU Fault

当前 Reset 源码枚举包含 FCCU、PLL_LOSS、CMU 与 LVR 等原因，因此必须在系统设计中保留故障证据接口，但这些枚举不足以证明独立 FCCU 驱动或某种具体故障路由已可用。

| 功能 | 建议归属 | V1.0 边界 |
|---|---|---|
| CMU 频率超限 | HAL CMU | 已有参考源码，完善三种事件动作 |
| PLL 失锁 | Clock/平台硬件安全 | 依手册确认是否自动切换或直接复位 |
| 欠压复位 LVR | Reset | 捕获复位证据 |
| 可编程电压监测 LVD | Power 或专用驱动 | 有独立能力时才新增接口 |
| FCCU 故障汇聚 | HAL FCCU | 先核实 SDK、路由、状态和清除规则 |
| Flash ECC | HAL Flash/平台异常处理 | 根据可纠正/不可纠正能力设计 |
| RAM ECC | 平台内存安全/Startup | 初始化、异常记录及保持策略 |
| CPU HardFault/BusFault 等 | 平台 CPU Fault handler | 最小可靠证据捕获，不依赖不安全外设 |
| CRC/MPU | HAL CRC / 平台 CPU 或 OS | 按实际需求，不阻塞核心系统发布 |

如增加 FCCU，优先采用静态配置、故障位图、状态查询、显式清除和硬件动作配置；不得在缺少芯片手册时自定义错误源号或宣称某些故障一定由 FCCU 汇聚。硬件直接复位与软件处理是不同路径。CPU Fault 处理须考虑栈损坏、总线不可用、Flash 故障；不直接调用 Shell、动态分配或复杂日志，故障快照只在确认安全的存储区域保存。安全管理策略由上层决定，不在 HAL 中实现灯光/继电器降级或复位次数锁定。

## 15. 系统启动、休眠、唤醒、故障和复位流程

### 15.1 启动阶段与错误传播

```text
Reset Handler / Boot
    ├─ 按硬件要求处理早期安全输出、运行中的 WDG
    ├─ 在清标志之前捕获 reset/wakeup 证据
    └─ 初始化 CPU/内存/Flash 等待周期及基础时钟
Board initialization
    ├─ HAL Reset 导入快照；HAL Clock 初始化/配置及回读
    ├─ HAL IRQ 配置（尚未启用未准备就绪的设备 IRQ）
    ├─ HAL WDG 接管/配置（如需更早，前移至 Startup）
    ├─ HAL CMU、必要安全监测（若需要时基则先建立时基）
    ├─ HAL Timer → Core Time；RTC（按需）；Runtime tick 配置
    ├─ HAL GPIO 片内 → HAL I2C/SPI → GPIO 外部扩展
    ├─ CAN/UART/ADC/PWM/Flash 等使用的外设
    └─ HAL Power 初始化及硬件能力检查（未进入休眠）
ECU / Services initialization
    ├─ 根据复位证据与模块状态执行安全/降级策略
    ├─ NvM、IoHwAb、CanIf/CanSM、CanNm、Power/WDG Manager
    └─ Runtime 启动 → 正常业务
```

流程为依赖约束，不是固定寄存器顺序。启动前安全电平依赖实际电路和早期 PinMux；GPIO 单点失败继续降级的共识不变。基础时钟、必须的 WDG/CMU、权威时间等关键资源失败时，应阻止依赖它的业务开始，不能由 `HAL_OK` 掩盖。Board 应逐项处理返回值，避免当前 `(void)hal_can_start_all()` 等忽略失败的做法；CAN 多通道最终移交 CanSM/CanIf，不要求 System HAL 实施时重构通信栈。

### 15.2 低功耗事务

| 阶段 | 所有者 | 必须完成的条件 |
|---|---|---|
| P0 业务仲裁 | Power Manager | 网络、诊断、NvM、输出与 RUN 请求允许休眠 |
| P1 外设准备 | 上层服务/驱动 | 停止或完成 TX、DMA、Flash 等操作，进入安全状态 |
| P2 调度交接 | Runtime | 不再启动新事务，按 OS 规则协调调度，建立时间锚点 |
| P3 硬件准备 | HAL Power | 确认模式、配置源与 MCU 唤醒路由；保存受影响基础配置 |
| P4 时钟监督转换 | HAL Power + Clock/CMU/WDG | 按手册顺序协调监测、时钟、Flash 等待周期和看门狗 |
| P5 最终检查/进入 | Runtime + HAL Power | 检查新增 RUN 请求、硬件 pending 与中断竞争，按硬件规定原子化睡眠交接 |
| P6 唤醒 | 硬件 + HAL Power 或 Startup | 先捕获原因，再恢复必要的时钟和基础硬件 |
| P7 恢复 | Runtime/Services | 恢复时间 epoch/调度、外设、通信与业务，验证唤醒 |

不能采用“先清全部 pending，再无条件 WFI”的通用伪代码。最后一次事件检查与睡眠指令之间的竞争必须按芯片及 RTOS 支持的机制解决。清标志前先记录证据；新的唤醒应中止睡眠或可靠唤醒。不能为解决竞争而在全局关中断期间执行慢速外设操作。FreeRTOS 深睡眠需要适配实际 port 的调度/唤醒机制，不能在普通任务直接关 SysTick 并 WFI；Tickless Idle 只是一种调度空闲优化，不能替代 ECU 休眠仲裁。

失败时按已完成阶段逆序撤销，恢复原先门控、CMU 活动状态和 WDG 策略（前提是硬件允许）；若无法恢复，通知上层进入确定的安全处理，禁止返回普通业务。不得为方便回滚而清除已锁存的真实故障。休眠前发生故障或 Flash Busy 时应中止进入，而不是压制故障。

### 15.3 两条唤醒路径

```mermaid
flowchart TD
    W[硬件唤醒事件] --> R{硬件是否导致复位}
    R -->|否，保持型| A[捕获 wakeup flags]
    A --> B[恢复时钟和验证稳定]
    B --> C[恢复必要 CMU / WDG / IRQ]
    C --> D[Core Time 与 Runtime 恢复]
    D --> E[外设及通信恢复]
    E --> F[Power Manager 验证并恢复业务]
    R -->|是，复位型| S[Reset Handler / Boot]
    S --> T[早期捕获 reset + wakeup 证据]
    T --> U[正常启动初始化与故障判定]
    U --> F
```

保持型路径只恢复实际丢失的配置；若硬件恢复要求在正常 IRQ 处理前完成时钟恢复，则须在平台规定的时机完成，避免中断运行在错误时钟环境下。复位型路径不使用已失效 RAM 软件状态。唤醒验证若需要 NM 报文，先恢复足够的 CAN 接收路径，再由 CanNm/Power Manager 验证，不能要求先验证报文才能恢复接收。

### 15.4 时钟故障与复位

CMU/PLL 异常 → 硬件直接复位（配置且支持时）或 IRQ 锁存 → Safety Manager 依据产品策略处理；能够安全运行时才执行备用时钟切换、故障记录或软件复位。严重故障可能使 CPU 或 Flash 不可用，硬件复位及安全电路应独立可靠，软件不作无条件保证。下次启动 Reset 快照用于归因，复位次数和诊断持久化由上层实现。

## 16. 与外设 HAL 及上层服务的契约

| 外设/服务 | 基础系统需要提前保证的契约 |
|---|---|
| GPIO | 门控先于 PinMux；片内/外部两阶段；无毛刺输出；IRQ 与 wakeup route 分离；单点故障可观测降级 |
| CAN | 单控制器 Clock/IRQ/Reset、权威 RX 时间戳、逐帧 TX 完成；MB/FIFO；停止/恢复由驱动；硬件唤醒保留 |
| CANTRCV | 外部器件控制由独立 HAL CANTRCV，待机/唤醒条件按型号；不进入 MCU HAL Power 内部 |
| CanIf/CanSM/CanNm | 报文、网络协调和协议唤醒职责不变；硬件进入低功耗由 Power Manager 协调 |
| UART/Shell | 配置波特率基于实际工作频率；恢复后重新校验；调试输出不妨碍睡眠和故障处理 |
| I2C/SPI | 时钟、超时、IRQ/DMA；未完成事务不得切换时钟或休眠；扩展 GPIO 依赖 I2C 先就绪 |
| ADC/PWM/Timer | 静态硬件资源分配；工作时钟改变需停止并重新配置；PWM 输出安全值由产品负责 |
| DMA | 明确通道所有权、完成/取消及休眠前停止；不得在活动传输期间复位目标外设 |
| Flash/NvM | Flash Busy 与时钟、休眠、WDG 的约束；NvM 提供持久化完成和 RUN 请求 |
| IoHwAb | 逻辑信号扫描、消抖、滤波、诊断与安全状态；RS2260 不属于 GPIO HAL |
| Boot | 时钟、复位、WDG、向量表及 Flash 交接；不改变既定 AB 设计 |

经典 CAN 与未来 CAN FD 继续独立设计，不因此增加 FD 预留接口。多控制器管理属于 CanSM/CanIf，HAL CAN 只管理单个控制器实例；GPIO 保留 MCU 和 PCA9555/TCA9539 后端，RS2260 继续独立。这些已定边界不因 System HAL 设计而回退。

## 17. BareMetal、FreeRTOS、Host 与 Shell

### 17.1 运行后端

BareMetal：Runtime 单一主循环调用 Core Time 更新、调度和有限预算的外设 poll；普通 idle WFI 只在确认事件唤醒路径可靠时启用。当前 EVB 曾因 CAN 唤醒可靠性禁用 idle WFI，不能仅靠理论开启。FreeRTOS：Runtime task 与既有调度策略共存，Core Time 独立于 OS tick，OS Tick 归 port，使用合规的通知和等待。两者的 HAL API、设备状态、故障语义一致，不通过 `#ifdef FREERTOS` 分裂外设业务逻辑。

Host：同一公共 API，以静态内存和可控事件模拟 Clock 状态、CMU 偏高/偏低、Reset 原因、WDG 超时、计数器回绕、Power 保持/复位唤醒。时间由测试推进，不依赖墙上时钟或真实 sleep。模拟 RESET 可由测试 harness 重新建立一次启动生命周期，不把真实 MCU reset API 的不返回语义改成业务继续运行。Host 的确定性故障注入不等于验证真实中断抢占、寄存器时序、电流或硬件复位；仍须 EVB 测试。

### 17.2 Shell

保持模块自带命令，遵循 `hal_sh_print`，不引入新的 printf/半主机依赖。查询状态时检查返回码；不把 UNKNOWN、未初始化或失效状态打印为 OK。命令示例：

| 模块 | 查询命令 | 受控调试命令 |
|---|---|---|
| Clock | clock / clock list / clock get / clock diag | clock cfg |
| CMU | cmu / cmu status / cmu diag | cmu start/stop/clear |
| Reset | reset cause | reset system / module（严格限制） |
| IRQ | irq status（按需） | 默认不开放任意修改 |
| Timer | time / timer status | Host 专用计数注入 |
| WDG | wdg status | 仅 EVB 允许的专用测试 |
| Power | power status / wakeup | 仅测试路径，经 Runtime 进入 |

复位、关闭监测/WDG、低功耗、时钟变更不得绕过所有权和安全约束。命令使用静态配置枚举/映射，严格检查参数；不要为 Shell 暴露所有私有寄存器结构。生产可裁剪修改命令，保留需要的只读诊断。ISR 不打印，故障日志延后到允许执行的上下文。

## 18. 现有代码审查、实施路线与迁移

### 18.1 基线差距

| 模块 | 已有证据 | 需要完成 |
|---|---|---|
| Clock | SDK 静态句柄、cap map、两阶段配置、读回、Shell | 统一 Startup 配置、去掉隐式 div=1、预检、期望频率、门控所有权、恢复 |
| CMU | 三个上传文件；现有基线 tree 中未见集成 CMU | 集成 cfg_cmu/IRQ；POLL 读取、边界/门限、锁存并发、Clear 与 Start 分离 |
| Reset | 原因位图、主原因、系统和模块复位 | 早期快照与 Boot 交接、完整 info、验证 Configure 对 sticky 的影响 |
| IRQ | save/restore PRIMASK 已存在；兼容嵌套接口 | 核实优先级、IRQ ID 映射、分组及 ISR/OS 边界、并发测试 |
| CPU | `platform/cvm0146/cpu.c` WFI | 保留，明确 Runtime/Power 责任，按需新增内核操作 |
| SysTick | 裸机/RTOS 实现，1ms 运行路径 | 修复 period 公式、tick/ms 混用、分离权威时间，延时检查 |
| Timer/Core Time | core periodic/runtime 已有；当前运行使用 SysTick | 选定自由运行硬件资源、回绕换算、迁移全部权威时间调用 |
| WDG | soc_disable_watchdog，Board 启动关闭 | HAL WDG、启动交接、锁定/窗口/低功耗验证 |
| Power | 已讨论架构，当前基线未见实现 | 实际模式及唤醒资源矩阵、进入/恢复、Runtime 协调 |
| RTC/FCCU/ECC | 需核实硬件能力；Reset 有相关原因枚举 | 实证后再决定是否独立实现 |
| Flash | 本次不做完整驱动代码审计 | 明确操作及 Clock/IRQ/WDG/Power 约束 |

### 18.2 分阶段实施

| 阶段 | 工作包 | 退出条件 |
|---|---|---|
| S0 基线与能力核查 | 记录最新 commit、SDK 版本、Startup、芯片参考手册、时钟/复位/IRQ/低功耗能力 | 配置来源、证据与未知项明确；不先大规模改目录 |
| S1 系统基础 | Clock、CMU、Reset、IRQ、CPU | 现有 CAN/UART/GPIO 可运行；时钟预检、复位快照和监测测试通过 |
| S2 时间基础 | Timer、Core Time、SysTick，RTC/低功耗计数能力 | 单调时基、回绕、ISR 时间戳、裸机/RTOS/Host 一致性通过 |
| S3 监督与存储 | WDG、Flash 约束、CPU Fault/FCCU/ECC 按需 | WDG 及复位原因、Flash/时钟安全约束可验证；未知功能不宣称支持 |
| S4 Power | HAL Power、唤醒源、保持型/复位型生命周期、Power Manager 交接 | 目标模式台架可反复进入/唤醒，失败不错误恢复业务 |
| S5 发布 | 联合回归、资源预算、文档和配置冻结 | 目标平台验收与适用范围记录完整 |

可以先冻结 S1/S2 公共接口候选，避免阻塞 CAN/GPIO 开发；不能在 S4 尚未验证时宣称全部 System HAL V1.0 已通过。各阶段独立提交、可回归，禁止同时搬动目录、替换 SDK、重写上层协议栈。先验证现有实现，再做最小必要修正。

### 18.3 关键迁移清单

| ID | 优先级 | 修改 |
|---|---|---|
| SYS-01 | P0 | 核实 Startup/SDK 时钟与复位标志行为，确定早期证据所有权 |
| SYS-02 | P0 | Clock 全表预检、显式父节点、期望频率及错误状态 |
| SYS-03 | P0 | CMU 门限范围及动作检查、POLL 硬件标志、IRQ 顺序和锁存 |
| SYS-04 | P0 | Reset 全原因快照与 Boot/APP 交接，外设复位合同 |
| SYS-05 | P0 | IRQ 保存恢复测试及 FreeRTOS 优先级验证 |
| SYS-06 | P0 | Timer 权威时间、Core 余数及最大跨度，SysTick 纠错 |
| SYS-07 | P0 | CAN 当前 `timestamp_ms` 及 Runtime 对 `hal_systick_ms` 的调用迁移；兼容策略同步 CAN 文档 |
| SYS-08 | P0 | WDG 接管及生产配置，验证超时/窗口与复位原因 |
| SYS-09 | P1 | 平台专属 ID/配置类型收敛，避免破坏现有调用者 |
| SYS-10 | P1 | RTC/保持计数与 Flash/ECC/FCCU 能力核查 |
| SYS-11 | P0 | HAL Power 模式支持矩阵与最终睡眠竞态处理 |
| SYS-12 | P0 | Clock/CMU/WDG/时间恢复失败路径及外设恢复验证 |
| SYS-13 | P1 | Shell 只读/修改权限、诊断、Host 注入 |
| SYS-14 | P0 | 三运行目标构建、台架测试、Flash/RAM 预算与发布记录 |

## 19. 联合验收与发布标准

以下为验收要求，尚未执行，不预填通过。每项记录适用平台、测试配置、输入、预期、实际结果、日志/波形及缺陷链接。硬件不支持的项目必须标明 N/A 及依据；未验证不能写 N/A。

### 19.1 Clock / CMU / Reset

- [ ] CLK-01 启动晶振/PLL/CORE/APB 等配置与 SDK 读回一致；关键时钟外部测量或等效手段验证。
- [ ] CLK-02 重复节点、非法 source/div、缺失父节点等配置在写硬件前被拒绝。
- [ ] CLK-03 boot_enable=false 的合法独占外设可后续 enable，门控不意外改变上游分频。
- [ ] CLK-04 Clock 部分配置失败可定位节点及阶段，不进入依赖该时钟的正常业务。
- [ ] CLK-05 Clock 重复 init 幂等；受控重新应用从真实硬件状态恢复。
- [ ] CMU-01 门限算例、最小/最大窗口、溢出/下溢、非法动作、重复通道测试。
- [ ] CMU-02 POLL 模式实际硬件超限可读；查询不清除。
- [ ] CMU-03 INT 高/低/同时标志捕获、伪中断、pending 与启动竞争测试。
- [ ] CMU-04 stop/clear/start 语义独立；清除不意外启动；故障历史保留符合契约。
- [ ] CMU-05 RESET 模式在受控台架验证复位动作及重启证据（如硬件支持）。
- [ ] RST-01 POR、软件复位、WDG、外部复位等可验证原因与全部位图正确。
- [ ] RST-02 CMU/PLL/LVR/Standby 等按实际支持测试，明确无法安全触发的验证手段。
- [ ] RST-03 Reset 快照早于清标志，clear 不改变本次快照，Boot 跳转 APP 不丢失证据。
- [ ] RST-04 外设硬件复位后软件队列、IRQ、时钟、事务恢复一致。

### 19.2 IRQ / Time / WDG

- [ ] IRQ-01 save/restore 初始开/关状态及嵌套 LIFO 正确。
- [ ] IRQ-02 所有启用中断配置 ID 合法，优先级与实际 NVIC 位宽一致。
- [ ] IRQ-03 FreeRTOS FromISR 优先级限制及高优先级锁存路径验证。
- [ ] IRQ-04 外设 init/stop 与 ISR 交错测试，无未初始化访问或丢失状态。
- [ ] TIM-01 原始计数方向、频率、位宽及实际回绕周期确认。
- [ ] TIM-02 Core 跨回绕、余数累积、最长更新间隔、毫秒回绕测试。
- [ ] TIM-03 SysTick 1ms 正确；其他周期正确配置或明确拒绝。
- [ ] TIM-04 RTOS tick 非 1000Hz 时权威时间仍正确（若支持该构建）。
- [ ] TIM-05 延迟 ISR/长时间关中断不导致权威时间丢失（在计数保持及最大间隔约束内）。
- [ ] TIM-06 CAN RX 原始时间戳转换与队列有效年龄正确，休眠 epoch 不混用。
- [ ] TIM-07 Flash/长操作等待不依赖被冻结的 Core 快照，超时可终止。
- [ ] WDG-01 WDG 初始化、锁定、不可更新及窗口约束检查。
- [ ] WDG-02 正常刷新与超时故障，复位原因可捕获。
- [ ] WDG-03 Boot/APP 交接及长操作符合刷新期限，量产不默认关闭 WDG。

### 19.3 Power / 外设联动

- [ ] PWR-01 实际支持模式及保持/复位行为完成能力矩阵，未知模式明确拒绝。
- [ ] PWR-02 GPIO/CAN/RTC 等唤醒源逐项验证（按硬件支持及板级配置）。
- [ ] PWR-03 休眠准备期间新 RUN 请求、pending 事件及最后检查竞态测试。
- [ ] PWR-04 Flash/DMA/通信 Busy 等条件阻止不安全休眠。
- [ ] PWR-05 停止受影响 CMU 后受控切换时钟，不发生错误复位；真实故障证据不丢。
- [ ] PWR-06 唤醒后恢复 Clock/CMU/WDG，硬件读回符合配置。
- [ ] PWR-07 保持型与复位型唤醒路径分别验证；时间连续或明确失效。
- [ ] PWR-08 进入失败、恢复失败有明确状态；不会带着未知时钟恢复业务。
- [ ] PWR-09 CAN、UART、ADC、GPIO 等恢复后功能与时间正确；输出无非预期动作。
- [ ] PWR-10 反复进入/唤醒测试，记录 EVB/目标板电流、时延、唤醒次数与异常。

### 19.4 工程与发布

- [ ] ENG-01 BareMetal、FreeRTOS、Host 构建及公共接口链接检查；无重复 SysTick/ISR。
- [ ] ENG-02 Host 确定性注入 Clock/CMU/Reset/WDG/Time/Power 故障，记录模型局限。
- [ ] ENG-03 CAN/GPIO/UART 现有功能回归；无关业务行为未改变。
- [ ] ENG-04 Shell 未知参数拒绝；量产调试修改命令裁剪。
- [ ] ENG-05 保存编译警告、链接 map、Flash/静态 RAM/任务栈预算及变化对比。
- [ ] ENG-06 所有硬件支持声明与参考手册/SDK/台架证据对应；待核实项清晰标记。
- [ ] ENG-07 公开接口、配置、生命周期、迁移说明与实际代码一致，版本记录明确。

发布不等于功能安全认证。台架通过不自动证明量产安全覆盖；ASIL、诊断覆盖率、故障反应时间等需要单独的产品安全需求、分析与验证。

## 20. Codex 执行约束及待确认事项

### 20.1 实施指令

1. 先读取最新仓库及本规范所列基线文件，记录与 `b09c30a` 的变化，不假设代码保持不变。
2. 查看实际厂商 SDK、SystemInit、参考手册、链接脚本和 defconfig；先核对硬件约束再写寄存器操作。禁止编造 SDK 函数、寄存器字段及 IRQ 号。
3. 按 S0–S5 工作包推进，先建立可复现的测试再修改。每次只修改与当前验收目标相关的代码，保留现有合理设计。
4. 公共接口变更必须同步调用者、配置、Shell、Host、测试与文档；不得用大量兼容宏掩盖不一致语义。优先复用现有 `hal_comm` 和类型。
5. 不创建未使用的模块、Ops 或通用管理框架；不增加动态内存；不改变既定 CAN/GPIO/Boot 产品边界。
6. 不绕开 HAL Clock、IRQ、Reset 的资源所有权；不为通过测试关闭 WDG/CMU 或忽略底层返回值；不使用无限等待。
7. 无法获取厂商证据时标记 blocker，保持该功能 NOT_SUPPORTED 或未发布状态。Host 测试通过不得代替真实硬件验证。
8. 每阶段提交报告：变更文件、接口迁移、配置和硬件依据、构建命令及实际结果、测试记录、资源变化、遗留缺陷和下一阶段阻塞项。

### 20.2 待确认硬件清单

| 项目 | 需取得的证据 |
|---|---|
| Clock | SOSC/FIRC/SIRC/PLL 频率范围及启动条件，分频能力，外设功能/总线时钟差异，Flash 等待周期，锁定与备用时钟机制 |
| CMU | 监测窗口与阈值寄存器位宽、±6 补偿、计数及比较规则、POLL 标志、停止/重启、复位动作、SIRC 精度、低功耗保持 |
| Reset | sticky flag 语义、Configure 副作用、复位/唤醒原因保持、各模块复位完成条件 |
| IRQ | NVIC 优先级实际位数、向量映射、pending 清除与 wakeup domain 关系 |
| WDG | 时钟源、锁定/更新、窗口、调试/休眠行为、启动与复位时序 |
| Timer | LPIT/其他自由运行资源是否可独占、计数频率及位宽、保持/调试行为 |
| RTC | 实际资源、计数/Alarm 能力、保持域、时钟精度与可唤醒模式 |
| Power | 电源模式、进入/退出顺序、RAM/外设保持、唤醒源路由、复位型唤醒、睡眠竞态处理 |
| FCCU/ECC/LVD | 实际硬件/SDK 可用性、故障路由、可读标志、硬件保护与复位机制 |
| Flash | 操作粒度、最大时间、RWW/RAM 执行、IRQ/WDG 约束、ECC 处理 |

### 20.3 参考源码

- 归元 ECU 基线：[commit b09c30a](https://github.com/binbinqb/guiyuan-ecu/commit/b09c30af4ce0e3571931bc210acfa6ee87da3254)。
- `hal/include/hal_clock.h`、`hal/clock/hal_clock_cvm014x.c`、`hal/clock/hal_clock_cmd.c`、`platform/boards/cvm0146_evb/cfg_clock.c`。
- `hal/include/hal_reset.h`、`hal/rst/hal_reset_cvm014x.c`、`hal/include/hal_irq.h`、`hal/irq/hal_irq_cvm014x.c`。
- `hal/include/hal_cpu.h`、`platform/cvm0146/cpu.c`、`platform/cvm0146/soc.c`、`hal/tick/hal_systick.c`。
- `platform/boards/cvm0146_evb/board.c`、`cfg_irq.c`（配置细节仍需核查）、`core/periodic.c`、`ports/baremetal/runtime.c`、`ports/freertos/runtime.c`。
- 用户提供的 `hal_cmu.h`、`hal_cmu_cvm014x.c`（配置、ISR、查询与 Clear）、`hal_cmu_cmd.c`（Shell）。CMU 参考文件不代表已合入上述 commit。
- 既有 CAN/Power、GPIO、总体架构 Markdown 规范。后续按实际代码与本次联合设计收敛。

### 20.4 最终结论

System HAL 不是第十三个底层模块，而是基础硬件资源的共同设计与发布基线。Clock 配置、CMU 监测、Reset 取证及复位、WDG 监督、CPU/IRQ 内核基础、Timer/Core Time 权威时间、RTC 保持时间和 HAL Power 低功耗协调各自独立，依靠清晰的所有权与生命周期形成整体。Flash/FCCU/ECC 等以实际硬件能力和必要合同纳入，而不是为架构完整性制造空接口。

先稳定基础资源，再推进外设 HAL 与 BCM 上层业务；让 BareMetal、FreeRTOS 和 Host 共享确定、可验证的接口。最终发布以真实代码、构建与台架验收为准。
