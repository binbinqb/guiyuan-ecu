# 归元 Shell 和 Kconfig 构建设计

归元用 Kconfig 选择 Shell 传输后端、外设实例和驱动模式。Keil Target 绑定一份默认配置，配置解析结果同时决定 C 宏和参与构建的源文件。裸机和 FreeRTOS 使用同一套 Shell 命令与外设公共接口。

## Shell 和传输后端

```text
命令表、行编辑、历史 → Shell 核心 → 字节流接口 → RTT 或 UART
                                           ├── RTT 上行和下行通道
                                           └── UART 公共接口 → 轮询或中断驱动
```

`services/shell/` 放命令解析、行编辑和命令表。工程通过配置选择一个传输后端，并装配需要的命令。RTT 和 UART 共用 `help`、`version`、`tasks`、`can stats` 等命令。外设命令只在对应模块启用时加入。项目可以关闭 Shell，也可以只保留查询命令。

| 后端 | 接收与唤醒 | 发送与积压 |
| --- | --- | --- |
| RTT | 通过 SEGGER RTT 下行通道读命令。调度器按周期检查 RTT 输入，即使调试器尚未接入也按预算返回。 | 使用 RTT 上行通道和非阻塞写。返回已接受的字节数，未写入的部分交给固定容量的待发送区。 |
| UART 轮询 | 通过 UART 公共接口轮询 RX。配置检查确保轮询间隔和每轮字节预算适配波特率、接收 FIFO 与主循环最大间隔。 | 按硬件可写空间提交数据，在单轮预算内返回。 |
| UART 中断 | ISR 将接收数据放进固定容量的队列并发布事件。若 FreeRTOS 的 IRQ 优先级允许，则由 ISR 通知调度任务。 | 驱动维护发送队列，由 TX 中断推进发送并报告丢弃或超限。 |

Shell 在任务或裸机主循环上下文执行。每轮限制输入和输出字节数，长命令分轮处理。传输变慢或 RTT 断连时，待发数据达到上限后按既定规则丢弃并计数。CAN、诊断和喂狗的时序独立于 Shell 输出速度。RTT 或 UART 轮询启用时，Shell 的下一次轮询也计入调度器的唤醒期限。

## 外设能力和模式

Kconfig 负责功能启停、外设实例和模式。板级 C 配置负责引脚、有效电平、IRQ、DMA 通道和收发器连接。配置生成时核对所选模式在目标板上可用，并检查互斥资源。UART 的波特率、缓冲容量和 Shell 轮询周期从同一份解析后的配置读取。

| 类型 | 选择方式 |
| --- | --- |
| UART | 每个启用实例选择轮询或中断。实现和板卡资源齐备后可加 DMA，必要时再细分收发方向。 |
| I²C、SPI | 按控制器实例选择支持的轮询、中断或 DMA。外部 EEPROM 依赖所绑定的 I²C 实例，和 I²C 的传输模式独立配置。 |
| ADC | 采样触发源与结果处理方式独立。按板级能力选择软件或硬件触发，再选择轮询、完成中断或 DMA。 |
| CAN | 可按通道选择硬件支持的接收路径。CVM0146 首版使用中断收帧和任务分发。硬件邮箱数量、收发器与引脚由板级指定。 |

每个实例在同一固件里只装配所选驱动。能够共享的初始化留在公共实现，差异较大的轮询、中断或 DMA 实现通过源文件清单选择。公共接口保留一致的提交、忙、完成和超时语义。启用中断或 DMA 时，构建检查对应资源和处理函数。Shell 使用的 UART 还要检查与 LIN 或其他独占消费者的实例冲突。

### CVM0146 首版 Kconfig 示例

以下片段展示选项之间的关系。CVM0146 EVB 的板级配置提供 UART2，后续增加板卡时由各自的能力配置限制菜单。

```kconfig
mainmenu "归元 ECU"

config BOARD_HAS_UART2
    bool
    default y

config UART2
    bool "启用 UART2"
    depends on BOARD_HAS_UART2

choice UART2_MODE
    prompt "UART2 传输模式"
    depends on UART2
    default UART2_MODE_IRQ

config UART2_MODE_POLL
    bool "轮询"

config UART2_MODE_IRQ
    bool "中断"
endchoice

config SHELL
    bool "启用 Shell"

choice SHELL_BACKEND
    prompt "Shell 传输后端"
    depends on SHELL
    default SHELL_BACKEND_RTT

config SHELL_BACKEND_RTT
    bool "SEGGER RTT"

config SHELL_BACKEND_UART
    bool "UART2"
    depends on UART2
endchoice
```

RTT 配置启用 `CONFIG_SHELL` 和 `CONFIG_SHELL_BACKEND_RTT`。UART 中断配置启用 `CONFIG_UART2`、`CONFIG_UART2_MODE_IRQ`、`CONFIG_SHELL` 和 `CONFIG_SHELL_BACKEND_UART`。把 UART 模式改为 `CONFIG_UART2_MODE_POLL` 即可切换轮询。Kconfig 只声明 `SHELL` 等符号，输出宏带 `CONFIG_` 前缀。配置生成器应检查 defconfig 中显式请求的选项是否被解析采用。依赖不满足导致回退时，报告配置项及原因并停止生成。

## Keil 配置和预构建

```text
Kconfig + 项目 defconfig
             ↓ configure.py
每个 Target 的 .config、autoconfig.h、源文件清单
             ↓ 生成对应 Target 的 Keil 文件组
一个 .uvprojx 中的 BareMetal 和 FreeRTOS Target
             ↓ Keil 构建前调用 prebuild.py
校验 Target 配置与源清单，生成版本头，再由 Arm Compiler 6 编译
```

- 仓库保留 Kconfig、分模块的选项定义、两个 Target 的 defconfig 和 Keil 工程模板。`scripts/configure.py` 用标准 Kconfig 解析器处理选项，根据解析结果生成目标专用的配置头和源文件清单。按 Target 名称更新模板中的构建信息，保留已有设备、调试器和链接设置。
- 裸机和 FreeRTOS 的生成头与产物放在各自目录。Keil 的 Include Path 只加入当前 Target 的生成目录。配置工具用同一份结果生成头和文件组，并记录输入及生成清单的指纹。切换 Shell 后端时，启用目标的文件组切到对应实现。UART 可以继续服务于项目的其他功能。
- `scripts/prebuild.py` 在 Keil 的 Before Build 阶段运行。它检查当前 Target 的配置和源文件清单是否与工程一致，并生成包含 Git 提交、Target 和配置标识的 `version.h`。编译前若发现配置变更或生成文件缺失，就提示重新生成工程。生成工程在打开 Keil 前完成，改配置后重新打开新生成的工程。
- 先支持按 defconfig 生成与复现。交互式 Kconfig 菜单和保存 defconfig 都可复用同一配置解析流程。

`ulp8` 的 `prebuild.py` 用 Git 提交信息生成 `version.h`。`Makefile` 使用配置和对象列表驱动 `prj.py` 生成工程，`uv5.py` 操作 Keil XML 文件组。归元沿用这三个职责，并把生成过程限定在具体 Target 上。Shell 和 Console 的分层可参考 `ulp8/src/drivers/console.c` 及 `ulp8/src/lib/shell/shell.c`。

## 验收

| 检查 | 通过条件 |
| --- | --- |
| 双 Target 与 Shell 切换 | 裸机和 FreeRTOS 分别用 RTT、UART 轮询和 UART 中断构建。相同命令在各组合中给出一致的结果。 |
| 配置和产物一致 | 用相同 defconfig 重跑生成，配置头与文件组一致。切换后端和驱动模式后核对 Map 文件中的实际实现。关闭 Shell 时，工程和 Map 中均不含 Shell。 |
| 非法组合 | UART 后端缺少 UART，IRQ 或 DMA 资源冲突，或者某模式无实现时，在生成工程前报告具体配置项。 |
| 调度影响 | 连续输入命令、输出积压及 RTT 断连时，记录 Shell 队列丢弃、CAN 周期偏差和 UDS 响应延迟，核对各自预算。 |
