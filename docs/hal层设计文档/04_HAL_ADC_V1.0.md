# 归元 ECU — HAL ADC V1.0 详细设计

## 1. 功能边界

HAL ADC 抽象 MCU 内部 ADC 物理转换资源，支持单次转换、静态通道组、软件触发和按硬件能力的定时/PDB 触发、IRQ/DMA 结果采集、校准与状态查询。V1.0 不把 RS2260、CD4067、HSD 电流、LSD 诊断、外部模拟开关阈值、软件消抖、业务单位换算放入 ADC。IoHwAb/器件层负责选通、稳定等待、采集调度、比例/偏移/阈值和有效性。多 ADC 实例允许独立工作；同一实例的转换资源不得被多个调用者重配置。

## 2. 结构及资源

`hal/include/hal_adc.h`、`hal/adc/hal_adc[_cvm014x|_host|_cmd].c`、`cfg_adc.c/.h`。每个 MCU ADC 一个静态对象；配置绑定物理 ADC 通道、参考源、采样时间、分辨率、触发方式、扫描顺序、缓冲容量、超时和 DMA/PDB 私有资源。不同 ADC 可有不同配置。Board 负责 GPIO AIN/PinMux、Clock、触发路由、PDB、IRQ/DMA 独占性；所有具体通道号、最高 ADC 时钟、校准约束均核对 SDK/勘误。分辨率 12 位仅为目标 BCM 示例，不假设所有 MCU 支持同一范围。

## 3. 数据模型及接口

```c
typedef struct hal_adc hal_adc_t;
typedef uint16_t hal_adc_channel_t; /* 平台物理通道 ID */
typedef struct {
    uint16_t raw;
    uint32_t timestamp_raw;
} hal_adc_sample_t;
typedef struct {
    uint32_t resolution_bits;
    uint32_t nominal_ref_uv;
    uint32_t adc_clock_hz;
    bool calibrated;
} hal_adc_info_t;

hal_status_t hal_adc_init(hal_adc_t *self);
hal_status_t hal_adc_deinit(hal_adc_t *self);
hal_status_t hal_adc_calibrate(hal_adc_t *self, time_ms_t timeout_ms);
hal_status_t hal_adc_read(hal_adc_t *self, hal_adc_channel_t channel,
    hal_adc_sample_t *sample, time_ms_t timeout_ms);
hal_status_t hal_adc_get_info(hal_adc_t *self, hal_adc_info_t *info);
hal_status_t hal_adc_get_diag(hal_adc_t *self, hal_adc_diag_t *diag);
```

`read()` 同步单次实际转换、输出样本仅 HAL_OK 有效；超时/非法通道不返回旧样本。原始结果 right-aligned、无符号；差分、超 16bit 结果不在首版范围。timestamp_raw 为经声明的转换完成/软件捕获时间，不承诺采样保持瞬间；硬件批量模式可提供批次时间戳及固定采样顺序，不伪造每样本真实时间。时间域变化按 Master 清除旧样本或显式标记 epoch。`nominal_ref_uv` 为标称配置，不宣称为实际测得 Vref；电压与电流换算在器件/IoHwAb。read 和校准只能在任务/启动上下文且 ADC 空闲时执行，不依赖被阻塞 Runtime 的时间快照。

## 4. 扫描与硬件触发

```c
typedef uint16_t hal_adc_group_id_t;
typedef enum { HAL_ADC_SW_ONCE=0, HAL_ADC_HW_REPEAT } hal_adc_group_mode_t;
typedef struct {
    const hal_adc_channel_t *channels;
    uint16_t channel_count;
    uint16_t scans_per_batch;
    hal_adc_group_mode_t mode;
} hal_adc_group_cfg_t;
typedef struct {
    uint32_t sequence;
    uint32_t timestamp_raw;
    uint16_t channel_count;
    uint16_t scan_count;
    uint32_t dropped_batches;
} hal_adc_batch_info_t;

hal_status_t hal_adc_start_group(hal_adc_t *self, hal_adc_group_id_t group);
hal_status_t hal_adc_stop_group(hal_adc_t *self);
hal_status_t hal_adc_read_batch(hal_adc_t *self, uint16_t *dst,
    uint32_t capacity, hal_adc_batch_info_t *info);
void hal_adc_poll(hal_adc_t *self);
```

组定义在静态板级配置，至少一个物理通道；批次容量为 `channel_count * scans_per_batch`（检查乘法溢出、内存及硬件上限），数据排列 `[scan0_ch0, scan0_ch1, ..., scan1_ch0...]`。同 ADC 一次仅一组运行；SW_ONCE 完成一批后停触发，HW_REPEAT 按配置连续采集。read_batch 非阻塞复制完整批次到调用者 buffer；capacity 不足返回 PARAM 且不消费；无完整批次返回 NO_DATA；停止后已完整发布的批次可消费，旧批次不混入新启动组，restart 前必须清理并记录丢弃。内部双缓冲或静态批次环，DMA 与 CPU 绝不同时写/读未完成 buffer；每个批次只发布一次，慢消费者导致满时丢新或停止采集（板级选择，统计明确），不得覆盖正在读取的批次。若硬件只能固定序列或不同通道采样周期，拒绝不支持的 group，不能靠不等价的软件重排冒充硬件同步。

触发链：Timer/PDB（或 MCU 对应触发器）-> ADC trigger -> ADC conversion -> DMA/IRQ -> 完整批次 -> HAL ADC -> IoHwAb。PDB/DMAMUX 为内部资源；所有 ADC 组开始前检查触发周期覆盖最坏完整序列转换时间（采样+转换+触发延迟+裕量），有 overrun/missed trigger 时记录并使受影响批次无效。多个 ADC 同步触发只有硬件支持且实测才声明同步；独立触发不保证采样同时。首版软件触发单次和组扫描为基本功能；硬件定时、DMA 按 MCU 和产品实际需要启用。

## 5. 校准、错误和转换安全

初始化顺序：Clock -> AIN/参考源稳定 -> SDK 配置 -> 必须的校准 -> 清旧 IRQ/DMA 标志 -> 软件状态 ready -> 开 IRQ/触发。校准在 ADC 无在途操作时完成，必须有界；失效时禁止有效结果，记录校准失败。唤醒/复位/参考源变化后依据硬件文档决定是否重新校准，不盲目沿用。ADC 频率、采样窗口必须考虑信号源阻抗、输入滤波 RC、MUX 导通阻抗及保持电容；平台指定采样时间并台架验证串扰、精度。高阻信号或切换通道后可由采集层安排额外等待/丢弃首样本，不在 HAL 隐含业务规则。超时、overrun、DMA error、非法通道使用已有 HAL_ERR_ADC_* 或公共错误码；诊断含 actual ADC clock、calibrated、valid batches、lost triggers、overrun、last_error、highwater。ADC 停止先关触发再停止转换/DMA，证明 buffer 不再被硬件访问，清未完成批次；故障无法停止则进入 FAULT。

## 6. MUX 与 IoHwAb

共享 ABC 地址线只由一个 MUX scan owner 控制：select address -> 按板级 RC 等待 -> 读取各数字 COM 与 ADC COM -> 发布逻辑信号 -> 下一地址。需要同步读 ADC 时不能与同实例自由运行组争用；Board 分配专用 ADC/时隙或统一采集调度。RS2260 不在 ADC channel enum 中出现；HSD CS 直接连接物理 ADC 时也不将电流诊断放入 HAL。若 ADC DMA 直接采集 MUX COM，必须保证外部选通和稳定与触发事件一一对应，否则使用软件扫描。

## 7. Host、Shell、低功耗及验收

Host 注入物理 channel raw 值、时间序列、校准/转换超时、组 overrun 和 DMA 错误；不把注入值当板级精度证明。Shell `adc list/info/diag/read`；直接 read 与运行组互斥，禁止随意更改校准或触发配置。低功耗前关触发、停 DMA、完成/废弃批次；恢复 Clock/PinMux/校准后才产生新有效样本。

| ID | 验收 |
|---|---|
| ADC-01 | 物理通道/分辨率/参考时钟检查，非法 ID 拒绝 |
| ADC-02 | 单次转换、超时、校准失败及恢复，错误无旧数据成功 |
| ADC-03 | 组扫描排列、完整批次、容量检查、两 ADC 资源隔离 |
| ADC-04 | Timer/PDB 触发顺序、实际采样率、漏触发检测（启用时） |
| ADC-05 | DMA 完整发布、慢消费者、停止/取消无内存竞争（启用时） |
| ADC-06 | MUX 与直连通道调度互斥；RC 稳定/高阻误差台架核查 |
| ADC-07 | 时间戳域、休眠唤醒及复位后数据有效性 |
| ADC-08 | 三目标构建；标准电压多点、温度/参考源/串扰测试和采样预算 |

实施前必须取得 CVM0146 ADC/PDB/DMA 寄存器/SDK 约束和勘误，不能假设其他 NXP 系列与其完全一致。
