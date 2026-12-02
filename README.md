# guiyuan-ecu
一个兼容裸机架构和rtos的汽车控制器软框架

[归元 ECU 软件架构设计](docs/architecture.md)

## CVM0146 EVB 构建

准备曦华 SDK 2-3、Keil MDK、Arm Compiler 6 和 CVA M01 1.8.0 Device Pack。SDK 可放在本地 `vendor/cva-m01xx/`，也可以用 `--sdk` 指定解压目录。由 PowerShell 在仓库根目录生成两个 Target。

```powershell
python -m pip install -r scripts/requirements.txt
$keil = 'C:\app\Keil_v5'
python scripts/configure.py --armclang "$keil\ARM\ARMCLANG\Bin\armclang.exe"
```

使用 `./scripts/open_keil.ps1 -Keil $keil` 打开工程，选择 `CVM0146_BareMetal` 或 `CVM0146_FreeRTOS`。启动脚本为 µVision 进程加入 `ARM/Segger` DLL 搜索目录。Keil 编译前会核对当前 Target 的配置和源码清单。AXF、HEX 和链接 Map 分别输出到 `build/cvm0146_can_diag/baremetal/` 与 `build/cvm0146_can_diag/freertos/`。

当前实现为裸机固件，提供 GPIO、时钟、1 ms 时基、UART2 与 CAN0 五类 HAL，并由 UART2 上的 `hal_sh` 命令解释器驱动台架验证。时钟树由 SDK 的 `SystemInit` 建立，裸机用 SysTick 中断累计毫秒，FreeRTOS 直接使用内核 Tick。独立启动样板关闭看门狗，产品固件由健康监督管理看门狗。

```text
hal/include/      跨平台接口（hal_comm / gpio / clock / irq / systick / uart / can）
hal/<module>/     框架层（段遍历、分发）+ <module>_cvm014x.c 平台实现
hal/sh/           命令解释器，命令经 hal_sh_cmd 链接段注册
platform/boards/  cfg_gpio / cfg_clock / cfg_irq / cfg_uart / cfg_can 板级数据表
```

`hal/` 移植自 `T:/CVM014x/Src/hal`，保留原有风格，不受编码规范的命名与注释规则约束。台架冒烟用 `python tests/bench_verify.py --port COM4 --channel 0`。[台架接线与官方示例](docs/bench.md) · [编码规范](docs/coding-standards.md)
