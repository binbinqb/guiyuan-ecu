# Flash 依赖契约

本文只约束 **HAL Flash 与其它模块之间的合同**，不定义分区、升级、NvM 策略。分区归 Bootloader，掉电一致性与存储策略归 NvM/Fee。

依据：`docs/hal层设计文档/Guiyuan_ECU_MCU_System_HAL_Design_V1.0.md` 第 13、14 章；能力项来自 CVM014x 用户手册 V2.5。

## 1. 当前状态

**未实现 HAL Flash 驱动。** 本文先行锁定约束，接口在真正需要写入时才落地。

公共接口候选（实现时按此形状，不提前造空壳）：

```c
hal_status_t hal_flash_read(uint32_t addr, void *buf, uint32_t len);
hal_status_t hal_flash_erase(uint32_t addr, uint32_t len);
hal_status_t hal_flash_program(uint32_t addr, const void *buf, uint32_t len);
hal_status_t hal_flash_get_status(hal_flash_status_t *st);
```

四件事必须在接口里写清楚：**地址单位（字节）、长度、对齐要求、受理与完成的区别**。同步还是异步取决于 SDK 实际能力，不做假异步。

## 2. 与其它模块的合同

| 关联资源 | 合同 | 落实方式 |
|---|---|---|
| Clock | 擦写频率与等待周期符合手册；忙状态下禁止不兼容的时钟切换 | 擦写前查 `hal_clock_get_freq`，不在 Flash busy 期间调 `hal_clock_cfg_apply` |
| Timer / Core Time | 超时**不得**依赖擦写期间可能无法服务的 SysTick ISR | 用 `hal_timer_timebase_raw()` 做有界等待，不用 `time_now_ms()` 快照——`time_update()` 由主循环驱动，擦写期间根本不会跑 |
| IRQ / CPU | 擦写期间可执行代码位置必须满足读分区限制；禁止无依据宣称可并行读写 | 需实测确认 RWW 能力，未确认前默认"擦写期间不取指" |
| WDG | 擦写最长时间 + 余量必须小于看门狗超时 | 当前 WDG 2000 ms；若实测擦除超过该值，必须延长超时或在擦写内部分段刷新（**分段刷新需有健康依据，不能无条件喂**） |
| Power | Busy 期间上层持 RUN 请求并拒绝休眠 | 休眠交接检查必须包含 Flash busy 条件 |
| Reset | 复位打断擦写时 HAL 不保证数据完整性 | 由 Boot/NvM 负责验证与恢复；HAL 只如实报告操作未完成 |
| Safety / ECC | 错误与地址信息按实际能力上报，不静默吞掉 | 见第 4 节 |

## 3. 待实测项（实现前必须补齐）

以下数据手册未直接给出，必须上台架实测，否则无法定 WDG 超时：

- 单扇区擦除最大耗时（含温度、寿命末期最坏情况）
- 单次编程（64 bit 或一行）最大耗时
- 擦写期间中断能否正常响应，取指是否必须位于 RAM
- 擦写期间读取 `hal_timer_timebase_raw()` 是否受 RWW 限制

实测结论写回本文件，并同步 `cfg_wdg.timeout_ms`。

## 4. FCCU / ECC 能力（已核实，未实现）

**能力存在，当前不实现驱动**——文档要求"先核实 SDK、路由、状态和清除规则"，在缺少逐故障源依据时不得自定义错误源号。

| 功能 | 手册依据 | 现状 |
|---|---|---|
| Flash ECC | 手册 §21.2：单比特纠错、多比特不可纠正；Flash 控制器对每 64 bit 数据做 ECC 检测 | 硬件具备；异常入口 `FTFC_Fault_Handler`（启动向量表已存在），当前未接管 |
| SRAM ECC | 手册：SEC-DED（单比特纠正、双比特检测），另提供 ECC 测试功能 | 硬件具备；未实现初始化与异常记录 |
| EIM 注错 | 手册：对 ECC 数据源与结果注错 | 可用于验证 ECC 路径，未接入 |
| FCCU 故障汇聚 | 手册第 24 章（复位后配置、CTRL/OP_CTRL/CFG/状态与锁定寄存器） | SDK 有 `fccu` 驱动；未接入，故障源路由未核实 |

实现时的约束（来自文档第 14 章）：

- 静态配置、故障位图、状态查询、显式清除、硬件动作配置，五者分离。
- 不得在缺少手册依据时宣称某个故障一定由 FCCU 汇聚。
- 硬件直接复位与软件处理是**两条不同路径**，不能混为一谈。
- 安全降级策略（灯光/继电器/复位次数锁定）属上层，不在 HAL 内实现。

## 5. 与 WDG 的联动（已落地）

`sys` 命令可读 `reset mask`。bit4 对应 `HAL_RESET_CAUSE_WDG`，已实测验证：正常运行期间 mask 为 `0x808`（bit3 PIN + bit11 SYS）；停止喂狗触发超时复位后变为 `0x18`（bit3 PIN + **bit4 WDG**，软件复位位因重新上电而消失），WDG 位被正确捕获。

这意味着 Flash 擦写超时若导致看门狗复位，复位原因可追溯，不会被误判为普通上电复位。
