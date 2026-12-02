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
