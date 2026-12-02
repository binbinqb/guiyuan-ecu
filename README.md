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

打开 `project/cvm0146_can_diag/cvm0146_can_diag.uvprojx`，选择 `CVM0146_BareMetal` 或 `CVM0146_FreeRTOS`。Keil 编译前会核对当前 Target 的配置和源码清单。AXF、HEX 和链接 Map 分别输出到 `build/cvm0146_can_diag/baremetal/` 与 `build/cvm0146_can_diag/freertos/`。

当前实现用于验证双 Target 启动和 PTD1 心跳。GPIO、时钟、看门狗和 LPIT 时基通过曦华 SDK 驱动访问。独立启动样板关闭看门狗，产品固件由健康监督管理看门狗。[台架接线与官方示例](docs/bench.md) · [编码规范](docs/coding-standards.md)
