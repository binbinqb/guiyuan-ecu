# 归元 ECU — HAL CANTRCV V1.0 详细设计与定版规范

## 1. 定位与范围

面向独立 CAN 收发器静态实例，支持普通 GPIO 模式控制及实际硬件可提供的唤醒检测、状态、故障证据。CANTRCV 不管理 CAN frame、波特率、MB/FIFO、BusOff 策略、CanNm 报文、多个逻辑网络或 MCU 休眠。CAN 控制器 HAL 与收发器 HAL 平行，由 CanIf/CanSM 协调；Power Manager 管理整机休眠，HAL Power 管理 MCU 硬件唤醒路由。只做 Classic CAN 系统的收发器驱动；器件物理层可兼容 CAN FD/SIC 不代表增加 CAN FD 栈。V1.0 不做 LIN/LINTRCV、选择性唤醒/PN 或通用 SBC 管理。多器件可通过不同 Ops 扩展，不修改公共枚举增加每个品牌的私有模式。

## 2. 器件能力及参考依据

| 器件族 | 公开资料确认的主要能力 | 后端建议 |
|---|---|---|
| TJA1040 | Normal/Standby，STB 控制，低功耗接收/唤醒路径 | 单 STB 类型 |
| TJA1042 | Normal/Standby，总线唤醒 | 单 STB 类型 |
| TJA1044 | Normal/Standby，总线唤醒，RXD 与唤醒/总线状态相关 | 单 STB 类型 |
| TJA1462 | Normal/Standby，SIC 物理层向下兼容经典 CAN | 单 STB 类型，验证器件专有时序 |
| TJA1043 | 由 STB_N/EN 控制的多模式、Sleep、唤醒、ERR_N 状态、INH | 独立多模式后端 |

来源为 NXP 产品页/HTML 文档：[TJA1040](https://www.nxp.com/products/interfaces/can-transceivers/legacy-can/high-speed-can-transceiver-with-standby-mode%3ATJA1040T)、[TJA1042](https://www.nxp.com/products/TJA1042)、[TJA1042 modes](https://docs.nxp.com/bundle/TJA1042/page/topics/operating_modes.html)、[TJA1044 modes](https://docs.nxp.com/bundle/TJA1044/page/topics/operating_modes.html)、[TJA1462 modes](https://docs.nxp.com/bundle/TJA1462/page/topics/operating_modes.html)、[TJA1462](https://www.nxp.com/products/TJA1462)、[TJA1043](https://www.nxp.com/products/TJA1043)、[TJA1043 Sleep](https://docs.nxp.com/bundle/TJA1043/page/TJA1043/topics/sleep_mode.html)。资料只支持器件族能力；具体 BOM 后缀、VCC/VIO/VBAT 供电域、STB/EN/ERR_N 真值表、wake flag 清除条件、等待时间、RXD 行为均必须按对应数据手册和原理图核实。未将 PDF 中未逐页验证的时序值写成量产常量。当前 EVB 源码 `cfg_gpio.c` 的 CAN0_STB 是 PTC1、PP1；`board.c` 直接写逻辑 0，不能据此反推收发器具体型号。正式迁移需核对。

## 3. 目录、静态实例与能力

```text
hal/include/hal_cantrcv.h
hal/cantrcv/hal_cantrcv.c
hal/cantrcv/hal_cantrcv_stb.c      # 共用机制，器件时序/能力仍按型号配置
hal/cantrcv/hal_cantrcv_tja1043.c  # 复杂多模式（按实际 BOM 实施）
hal/cantrcv/hal_cantrcv_host.c
hal/cantrcv/hal_cantrcv_cmd.c
platform/boards/<board>/cfg_cantrcv.c/.h
```

每个物理收发器一个 `hal_cantrcv_t`（静态对象，obj+ops+ctx）。Board 绑定 GPIO 控制脚、状态脚、唤醒路径、供电域、初始安全模式、器件支持能力和已验证的时序；不存在的脚显式 absent，不能当编号 0。关键 STB/EN/wakeup 应优先 MCU 片内 GPIO 或可靠保持电路；如果扩展 GPIO 在睡眠掉电/总线不可用，不能将其视为可执行唤醒/安全控制。原生 RXD 可能已由 CAN PinMux 占用；不能为了采样把复用切回 GPIO 破坏通信，应使用可用的输入采样、控制器 wake event、专用 ERR_N 或板级唤醒路径。每个实例不直接保存逻辑 network，CanIf/CanSM 维护映射。

## 4. 公共 API 与模式契约

```c
typedef struct hal_cantrcv hal_cantrcv_t;
typedef enum {
    HAL_CANTRCV_NORMAL = 0, HAL_CANTRCV_STANDBY, HAL_CANTRCV_SLEEP
} hal_cantrcv_mode_t;
#define HAL_CANTRCV_CAP_NORMAL        (1UL << 0)
#define HAL_CANTRCV_CAP_STANDBY       (1UL << 1)
#define HAL_CANTRCV_CAP_SLEEP         (1UL << 2)
#define HAL_CANTRCV_CAP_WAKE_OBSERVE  (1UL << 3)
#define HAL_CANTRCV_CAP_WAKE_CONTROL  (1UL << 4)
#define HAL_CANTRCV_CAP_WAKE_HW_CLEAR (1UL << 5)
#define HAL_CANTRCV_CAP_MODE_FEEDBACK (1UL << 6)
#define HAL_CANTRCV_WAKE_BUS          (1UL << 0)
#define HAL_CANTRCV_WAKE_LOCAL        (1UL << 1)
#define HAL_CANTRCV_WAKE_UNKNOWN      (1UL << 2)

typedef struct {
    hal_cantrcv_mode_t requested_mode;
    hal_cantrcv_mode_t mode;
    bool mode_valid;
    bool mode_hw_confirmed;
    bool transitioning;
    bool wake_valid;
    uint32_t wake_flags;
    uint32_t wake_count;
    hal_status_t last_error;
} hal_cantrcv_status_t;

hal_status_t hal_cantrcv_init(hal_cantrcv_t *self);
hal_status_t hal_cantrcv_set_mode(hal_cantrcv_t *self, hal_cantrcv_mode_t mode);
hal_status_t hal_cantrcv_get_mode(hal_cantrcv_t *self, hal_cantrcv_mode_t *mode);
hal_status_t hal_cantrcv_get_caps(hal_cantrcv_t *self, uint32_t *caps);
hal_status_t hal_cantrcv_enable_wakeup(hal_cantrcv_t *self, bool enable);
hal_status_t hal_cantrcv_check_wakeup(hal_cantrcv_t *self, bool *detected);
hal_status_t hal_cantrcv_clear_wakeup(hal_cantrcv_t *self);
hal_status_t hal_cantrcv_get_status(hal_cantrcv_t *self, hal_cantrcv_status_t *status);
void hal_cantrcv_poll(hal_cantrcv_t *self);
```

保留 CAN/Power 原稿已有 API；新增 caps/status/poll。`set_mode` 为同步有界操作，返回 HAL_OK 表示控制引脚/设备操作及该模式所要求的稳定时间已经完成；具有实际反馈时按手册验证模式，无反馈只能报告由命令推断的模式且 `mode_hw_confirmed=false`。如果 SLEEP 可能通过 INH 导致 MCU 失电，不能承诺调用返回：仅在已完成系统休眠交接的专门板级路径允许这种硬件模式，恢复从 Reset/Wakeup 重新捕获；若本板无法证明该契约则 SLEEP 返回 NOT_SUPPORTED。STANDBY 不伪装成 SLEEP。Listen-only/Go-to-sleep 作为复杂器件内部转换步骤，不在本版公共模式中虚构；CanIf 静默通信主要由控制器/发送准入完成，不要求每个收发器有独立 listen-only。

`enable_wakeup` 只控制收发器实际支持的 wake detection/通知能力；常开硬件唤醒不能被软件虚假关闭。若无独立控制能力返回 NOT_SUPPORTED；MCU 唤醒屏蔽由 HAL Power 管理，不等于物理收发器不检测总线。`check_wakeup` HAL_OK + false 必须表示已配置的可信检测路径未报告事件，而不是无可用硬件标志。无可观察路径返回 NOT_SUPPORTED，事件来源不明确时使用 UNKNOWN，不猜 BUS/LOCAL。`clear_wakeup` 清除软件锁存及能够合法清除的硬件标志；不能通过模式切换隐式破坏通信或唤醒证据，硬件若无独立清除能力，按型号定义合法清除时机，无法清除/仍 active 返回 NOT_READY 或 NOT_SUPPORTED。clear 不自动启动通信。

## 5. Ops 与后端

```c
typedef struct {
    hal_status_t (*init)(void *ctx);
    hal_status_t (*set_mode)(void *ctx, hal_cantrcv_mode_t mode);
    hal_status_t (*get_mode)(void *ctx, hal_cantrcv_mode_t *mode, bool *confirmed);
    hal_status_t (*set_wakeup)(void *ctx, bool enable);
    hal_status_t (*read_wakeup)(void *ctx, uint32_t *flags);
    hal_status_t (*clear_wakeup)(void *ctx);
} hal_cantrcv_ops_t;
```

此 Ops 为实现候选，公共层保存静态对象、能力和软件锁存；不支持的可选 Ops 为 NULL 并返回 NOT_SUPPORTED。单 STB 后端可共用 GPIO 写入机制，但每器件采用确认过的真值表和进入/退出延时；逻辑 `hal_gpio_write()` 反相规则只应用一次。后端不能硬编码 TJA1043 与 TJA1042 具有相同 STB 极性。复杂后端依据 EN/STB_N 的完整模式转换序列、ERR_N 在各模式的不同含义、WAKE/INH 与供电行为设计；必须用原理图确定 INH 是否导致 MCU 掉电，不能把 INH 当普通 MCU 输出脚。不要读普通运行中的 RXD 低电平当网络唤醒；只在已配置低功耗观察窗口根据硬件证据锁存事件。外部器件供电丢失时 `mode_valid=false`，不得凭缓存宣称 Normal。

## 6. 生命周期与故障处理

UNINIT -> 已配置安全模式 -> TRANSITION -> NORMAL/STANDBY/SLEEP（实际能力）或 FAULT/未知。init 要求 GPIO ready、供电有效、TXD 默认 recessive（由板级/控制器保障），先捕获可读取的唤醒证据，避免切 Normal 后丢失证据；默认启动安全模式由 Board 定义。CanIf 在控制器和收发器均 ready 前禁止发送。模式变换只由单一网络状态所有者调用，禁止 ISR 直接切换；等待用权威 raw 或经验证硬件等待，有界。任何 GPIO/I2C/SPI（未来后端）写入失败、模式反馈异常或不稳定电源使模式状态无效，报告错误；不得自动反复切换或发送测试帧。故障处理后的复位/重试由 CanSM 或系统策略控制。poll 只采集可信 wake/status、完成软件事件锁存，不运行网络状态机；不产生 NM 报文。若采用 GPIO/控制器中断记录事件，ISR 只锁存证据，处理和通知由 poll；读取与清除使用短临界区及硬件旗标重检防丢事件。事件数按观察到的独立锁存事件计数，不保证总线上每次唤醒脉冲计数。

## 7. 与 CanIf/CanSM/CanNm/Power 的联动

```mermaid
graph TD
    NM[CanNm] --> IF[CanIf]
    SM[CanSM] --> IF
    IF --> C[HAL CAN]
    IF --> T[HAL CANTRCV]
    PM[Power Manager] --> SM
    PM --> HP[HAL Power]
    T --> G[HAL GPIO / device IO]
    C --> H[MCU CAN]
    HP --> W[MCU wakeup routes]
```

正常启动：CanSM 请求通信 -> 保证控制器安全 TXD/时钟和收发器 Normal（具体先后按器件）-> 等稳定 -> CanIf TX/RX Online。退入低功耗：CanNm/CanSM 完成网络策略 -> CanIf 停止新 TX、完成/取消在途帧 -> CAN 控制器与收发器进入各自兼容状态 -> 配置并确认唤醒源 -> Power Manager 请求 HAL Power 最终休眠；不能提前清除刚发生的唤醒事件。被动唤醒：硬件唤醒 MCU 或恢复供电 -> HAL Power/Reset 捕获证据 -> 保持型恢复或重新启动 -> HAL CANTRCV/控制器获取唤醒原因 -> CanSM 协调恢复通信 -> CanNm 执行协议唤醒和验证。某些验证需要先恢复 CAN 接收；CanNm 不在 MCU 深睡期间运行。唤醒能力、第一帧可能丢失和唤醒有效性由系统联合测试。并非所有 CAN 网络都启用 CanNm，按项目配置。

## 8. Host、Shell 与验收

Host 后端记录 STB/EN 命令、可配置能力、模式稳定/失败、总线/本地/未知唤醒、保持型/复位型供电事件；不声称验证物理层电气行为。Shell `cantrcv list/status/caps` 默认只读；`mode/clear` 仅受控台架且 CanSM 已释放所有权。迁移现有 Board 直接写 `CAN0_STB` 的逻辑，改为使用收发器实例，由 EVB 启动路径先驱动控制器/收发器，后续交由 CanSM；不保留两个所有者。

| ID | 验收 |
|---|---|
| TRCV-01 | 每个真实 BOM 型号能力表/真值表/供电域核对；不支持模式明确拒绝 |
| TRCV-02 | MCU 上电/复位 STB/EN/TXD 安全电平，无意外显性输出 |
| TRCV-03 | Normal/Standby 转换时序、无反馈/反馈区分、错误状态 |
| TRCV-04 | 独立 Sleep/INH/local wake（仅实际支持且板级验证时） |
| TRCV-05 | 低功耗唤醒路径及锁存、clear 不丢事件，普通 RXD 不误判 |
| TRCV-06 | 多实例独立、CanSM 与 Shell 无双重控制，停止/恢复 TX 语义一致 |
| TRCV-07 | 保持型/复位型唤醒与 Reset/Power 联合测试；休眠边界事件竞争 |
| TRCV-08 | GPIO 失败、供电丢失、无法读状态时不报告成功 |
| TRCV-09 | Host 三类唤醒注入、三目标构建、实车/台架唤醒电流与延迟 |

先实施实际 EVB/BOM 使用的单 STB 收发器后端，再实施产品确实用到的复杂收发器；其他候选型号仅能力设计，不要求每个型号都实现或声称通过台架。
