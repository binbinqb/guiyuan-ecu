# CVM0146 EVB 台架与官方参考

板载资源采用曦华 CVM0146 开发板快速入门 V2.0。PC 端端口号和 Kvaser 索引来自当前台架。换 USB 口或 CAN 设备后重新枚举。板卡手册由开发环境放在本机的 docs/mcu/ 目录。

| 用途 | 板载资源 | 当前台架 |
| --- | --- | --- |
| 启动指示 | 红色 LED 为 PTD1，低电平点亮。见手册第 7 页表 3。 | 首个双 Target 工程默认每 500 ms 翻转一次。 |
| UART Shell | 板载 USB 转 UART 接 UART2。PTD17 为 RX，PTE12 为 TX，SDK 示例使用 ALT3。见手册第 9 页表 9。 | Windows 枚举到 COM4。首轮串口验证采用示例的 115200、8N1。 |
| CAN | 板载 CAN 通信 1 对应 MCU CAN0。J9-1 CAN_H、J9-2 CAN_L、J9-3 GND。PTE4 为 RX，PTE5 为 TX，SDK 示例使用 ALT5。PTC1 是收发器 STB，低为工作，高为待机。见手册第 9 页表 8 和第 14 页表 22。 | Kvaser Hybrid 2xCAN/LIN 物理 CH1 接板上 CAN0。本机 CANlib 枚举为 `channel=0`，另有虚拟通道。 |
| 调试与 RTT | J8 为 10 针调试接口，见手册第 19 至 20 页。 | Windows 检测到 J-Link USB 设备。由 Keil 或 J-Link 连接目标后验证 RTT。 |

## 官方示例的接入顺序

| 阶段 | SDK 示例 | 核对项 |
| --- | --- | --- |
| 启动 | `hello_world`、`blinky`、`lpit_periodic_counter`、`freertos` | 使用 Flash 启动与匹配的 scatter。按实际核心和外设时钟配置节拍。FreeRTOS 示例配置值为 48 MHz，当前归元板级配置从 SDK 启动代码和时钟驱动核对 120 MHz。FreeRTOS port 拥有 SVC、PendSV、SysTick，裸机用 SysTick 唤醒。两边从 LPIT 读应用时间。 |
| UART | `uart_polling_rx_tx`、`uart_interrupt_rx_tx`、`uart_dma_rx`、`uart_dma_tx` | 先启用 PORTD、PORTE 和 UART2 时钟，再复用引脚。从驱动读取 UART2 的输入频率。中断版在队列就绪后开启 RX 中断，并检查 TX 完成语义和 IRQ 优先级。 |
| CAN0 | `flexcan_tx_rx_mb`、`flexcan_tx_mb_rx_enhanceFF`、`flexcan_busoff` | `flexcan_tx_rx_mb` 中 PTC1 注释写高电平，`PinsDrv_WritePin()` 实参为 0，与手册一致。示例启用了 CAN FD，归元首轮 CAN0 周期报文和 DID 台架按经典 CAN、500 kbit/s 配置。核对邮箱、中断分组、接收过滤与 Bus-Off 恢复。 |
| 服务 | `can_dbc`、`uds_service`、`fee_demo`、`nvm_demo`、`can_bootloader` | DBC 和 UDS 示例各有自己的 SysTick 调用，归元用同一时基推进。先验证报告发送忙和多帧流控，再测存储擦写对通信的影响。Boot/App 采用各自的 Keil 工程和链接布局。 |

上述板载接口与主机枚举用于配置台架。USB 设备枚举与 MCU 调试连通、串口收发和 CAN 报文收发分别验收。

## 已验证的启动样板

两种 Target 均使用 Arm Compiler 6.7 编译并由 J-Link 烧录。复位运行后，每种固件读取 12 组输出锁存器和运行计数。两种固件均在 500、1000、1500、2000 ms 的调度点翻转 PTD1，启动错误和漏周期计数为 0。台架记录存放在本地 build/cvm0146_can_diag/ 对应 Target 的 flash_test.log。

## HAL 与 shell 台架验证

裸机固件 `CVM0146_BareMetal`（Code 85828 / RO 7736 / RW 120 / ZI 8732）由 J-Link V9.70 烧录，复位运行后经 UART2（COM4，115200-8N1）执行 `hal_sh` 命令。心跳改用蓝色 LED（PTA17），红绿两色留给输出验证。

| 项目 | 命令 | 结果 |
| --- | --- | --- |
| 时基 | `sys` | uptime 单调推进，missed=0，start_err=0 |
| 时钟 | `clock` | sys/core 120 MHz，apb 60 MHz，fls 8 MHz，uart2 源 60 MHz |
| 引脚注册 | `gpio list` | 11 个描述符全部注册，含 3 LED、3 按键、UART2、CAN0 |
| 输出 | `gpio LED_R 0` / `1` | 写后读回一致，LED 亮灭符合低电平点亮 |
| 输入 | `gpio BTN1~3` | 松开态读到 1；按下变 0 需人工确认 |
| CAN0 状态 | `can list` | run=1 baud=500000 rxmb=10 txmb=2 |
| CAN0 发送 | `can send 0 123 4 11 22 33 44` | Kvaser 收到 0x123 `11 22 33 44` |
| CAN0 接收 | Kvaser 发 0x321 | `rx` 计数由 0 增至 1 |

`can list` 中的 `drop` 在未注册接收回调时随每次轮询递增：内核把队列帧读出但无消费者，计入 `rx_drop_count`。这是记账语义，不代表总线丢帧。

冒烟脚本为 `tests/bench_verify.py`，覆盖上述 16 项检查（按键项需人工配合）。CAN1~CAN3 与 LIN 本阶段未注册、未验证。


## CAN0 裸机邮箱与增强 FIFO 验证（2026-12-03）

CVM0146 EVB 使用 COM4 和 Kvaser CH1，经典 CAN 500 kbit/s。默认使用邮箱接收。裸机 defconfig 加入 `CONFIG_CAN0_RX_FIFO=y` 并重新生成 Keil 工程后，可选用 CAN0 增强硬件 FIFO。

| 项目 | CVM0146 裸机台架结果 |
| --- | --- |
| 经典帧收发 | 两种模式均通过标准帧与扩展帧收发，检查 0 字节和 8 字节发送及确认。 |
| 硬件过滤 | 临时过滤表使用标准 ID `0x241` 精确匹配、扩展 ID `0x1ABCDE0` 和掩码 `0x1FFFFFF0`。邮箱和 FIFO 均只接收匹配帧。 |
| FIFO 顺序 | Kvaser 连续发送 12 帧，包含相同数值 ID 的标准帧和扩展帧。接收顺序、类型及载荷一致。 |
| 硬件溢出统计 | 屏蔽中断期间发送突发帧，两种模式的 `rx_hw_overrun` 均增加。该值记录硬件报告的溢出事件，`drop` 记录软件队列满丢帧。 |
| Bus-Off 与恢复 | 临时切换板载收发器到待机后发送，驱动报告一次 `HAL_ERR_CAN_BUS_OFF` 取消，发送成功计数不增加。恢复收发器后发送新帧成功。 |
| 生命周期与唤醒 | 停止后拒绝发送，重新启动后发送新帧且没有旧帧重发。CAN0 PNET 唤醒通过。 |

接收帧同时提供 ISR 采集时的毫秒时间和 FlexCAN 原始 16 位时间戳。发送完成由 poll 派发，`can diag 0` 可查看待确认帧数和恢复超时计数。两种接收模式各自配置，本轮台架使用 CAN0。 裸机镜像仿真覆盖 1 秒恢复超时与毫秒计数回绕，待确认句柄只收到一次 Bus-Off 取消。
