# 归元 ECU — HAL Flash V1.0 详细设计补充

## 1. 定位与前置条件

System HAL 原稿明确了 Clock/IRQ/WDG/Power/RWW 约束；本文补充实际驱动接口。HAL Flash 只执行 MCU 内部 PFlash/DFlash 物理读取、擦除、编程、校验及状态查询；不实现 Fee、NvM、UDS、AB 更新策略、FlashTool 或外部 SPI Flash。现有 Boot A/B 布局由项目配置管理，本文不改变任何地址分配。CVM0146 单 read partition、扇区/编程粒度、执行 RAM 路径、DFlash 并发和 ECC 行为须以具体芯片手册、SDK、勘误及台架证据确认。未验证时禁止假设 RWW。

## 2. 区域模型与 API

```c
typedef uint16_t hal_flash_region_t;
typedef struct {
    uint32_t base;
    uint32_t size;
    uint32_t erase_unit;
    uint32_t program_unit;
    uint8_t erased_byte;
    bool writable;
} hal_flash_region_info_t;
typedef struct {
    bool busy;
    bool fault;
    hal_status_t last_error;
    hal_flash_region_t region;
    uint32_t failed_offset;
} hal_flash_status_t;

hal_status_t hal_flash_init(void);
hal_status_t hal_flash_get_region_info(hal_flash_region_t region,
    hal_flash_region_info_t *info);
hal_status_t hal_flash_read(hal_flash_region_t region, uint32_t offset,
    void *dst, uint32_t len);
hal_status_t hal_flash_erase(hal_flash_region_t region, uint32_t offset,
    uint32_t len, time_ms_t timeout_ms);
hal_status_t hal_flash_program(hal_flash_region_t region, uint32_t offset,
    const void *src, uint32_t len, time_ms_t timeout_ms);
hal_status_t hal_flash_verify(hal_flash_region_t region, uint32_t offset,
    const void *src, uint32_t len);
hal_status_t hal_flash_get_status(hal_flash_status_t *status);
```

`cfg_flash` 静态白名单定义可访问区域及权限，Boot/APP 分别生成配置，不允许 App 通过公共 API 擦除 Boot、受保护区或正在执行的镜像。底层物理几何与逻辑区域分开；非均匀扇区通过静态扇区表或拆分区域描述，不伪装成均匀 erase_unit。offset、len 都为字节，先检查 offset <= size 且 len <= size-offset，避免加法溢出；禁止跨区域、空指针及写擦零长度，read/verify 零长度按明确 no-op 约定。擦除范围严格对齐实际扇区、编程严格对齐 program unit；不自动向外扩张擦除或 RMW 未授权邻接数据。若硬件支持的编程方向为 1->0，无法合法实现的位变化拒绝；即使位变化允许，也必须遵守同一 ECC phrase 重编程次数限制，不能把位检查当完整安全证明。未初始化、busy、权限、对齐、错误按 `hal_comm.h` 统一返回，已有 DFLASH 专用错误在 DFlash 后端保留，不扩展成业务 DTC。

## 3. 同步操作契约

首版提供同步、有界硬件操作。HAL_OK = 所有请求单元已执行且硬件不 busy、错误状态检查通过；program 不隐式保证全量 readback，调用者需显式 verify，若 SDK 强制验证则记录。擦写失败可能已改变部分内容，不保证原子性，不自动重试；记录失败区域/偏移，无法确定时标 unknown。read 在同一不可读分区忙时返回 BUSY 或由平台拒绝；禁止 CPU 直接解引用可能触发总线错误的地址。src 不允许指向擦写期间不可读取的 Flash 分区，实际由平台校验或在命令前拷贝至足够的静态 RAM；禁止隐式大栈 buffer。整个调用 timeout 覆盖所有操作单元，不能每扇区无界重置。建议 Boot/NvM 按物理单元分批组织大操作；若硬件不支持安全 abort，软件超时不能冒充停止成功，必须进入受控故障/复位路径，保持 busy/故障直到硬件可证明空闲。

## 4. RWW、时钟、IRQ、WDG 约束

```text
Acquire exclusive controller -> validate range/source/timebase/watchdog
-> prepare RAM-resident command path where required -> clear stale errors
-> launch command -> bounded raw-time wait -> collect hardware status
-> cache/prefetch synchronization if required -> release controller or FAULT
```

执行 RAM 路径不只是将一个函数标为 RAMFUNC：核对 linker map 中所有被调用函数、常量、跳转表、向量表、ISR、timebase 读取、WDG 服务、栈与 DMA 源数据均在擦写期间可访问区域。若不得服务 Flash 中 ISR，采用符合硬件及实时预算的受控屏蔽/迁移方案，不能长时间全局关中断而不评估 CAN/FIFO/WDG。超时由 RAM 可安全读取的硬件计数提供；不依赖 SysTick 中断或当前任务 time_update。Flash 等待周期由 Clock/Startup 管理，忙期间禁止相关时钟切换和低功耗。WDG 服务由既定监督/Boot 策略协调，不能在擦写循环无条件喂狗；最坏单元擦除时长超过 WDG 窗口时先调整设计而不是忽略 watchdog。硬件 ECC 错误按 SDK/安全异常路径处理，可纠正与不可纠正证据区分，不保证每次 read 都能以普通错误码返回（可能硬件异常/复位）。

## 5. NvM、Boot、Power、Reset 联动

NvM/Fee 维护数据完整性、掉电一致性、写入次数与回收策略。Boot 管理 inactive slot、校验/签名、提交标志、版本及回滚；HAL Flash 不决定活动分区。上层开始写擦前持有 RUN 请求，并在最终休眠检查时阻止新命令；Flash Busy 期间禁止非兼容 Power/Clock/Module Reset。不可避免的掉电、看门狗、欠压复位后，Reset 捕获原因，Boot/NvM 根据持久化记录恢复，HAL 不重放旧操作。使用测试专用区域，不在产线 Shell 暴露任意擦除/编程；调试需双重范围检查及独占所有权。

## 6. Host 与验收

Host 使用静态模拟存储区，按实际配置检查对齐、擦除态、可编程位变化、错误注入和操作时间；支持部分完成/模拟复位/掉电，不声称能模拟真实 RWW/ECC。文件后端若使用应限定测试临时目录，默认不覆盖产品镜像。Shell `flash info/diag` 只读。

| ID | 验收 |
|---|---|
| FLS-01 | 区域边界、对齐、整数溢出、权限、Boot/active slot 保护 |
| FLS-02 | 测试扇区擦除、编程、verify、非法位变化、尾部/相邻数据不受影响 |
| FLS-03 | 硬件错误、超时、部分成功、busy/无法 abort 处理 |
| FLS-04 | linker map/RAM 调用链和 IRQ/WDG/timebase 实证，核实 RWW |
| FLS-05 | 模拟及真实掉电中断擦写、复位原因、上层恢复策略联动 |
| FLS-06 | Clock/Power 阻止忙时切换，停止后恢复正常操作 |
| FLS-07 | Boot/APP/Fee 调用同一契约，三目标构建，记录最大擦写时间及栈/RAM |

必须先取得 CVM0146 Flash 几何、命令序列、等待周期、RWW、ECC、读/写寿命约束的官方证据，再写平台驱动。本文只定义接口与约束，不替代器件参考手册。
