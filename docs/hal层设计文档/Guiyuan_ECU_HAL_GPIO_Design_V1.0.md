# 归元 ECU — HAL GPIO V1.0 详细设计与定版规范

> 版本：V1.0（设计基线，待实现、测试与冻结）  
> 日期：2026-12-02  
> 项目：guiyuan-ecu / CVM0146 / BCM  
> 运行目标：BareMetal、FreeRTOS、Host PC-SIL  
> 现有源码基线：[`b09c30af4ce0e3571931bc210acfa6ee87da3254`](https://github.com/binbinqb/guiyuan-ecu/commit/b09c30af4ce0e3571931bc210acfa6ee87da3254)  
> 关联规范：《Guiyuan_ECU_CAN_Power_Design_V1.0.md》《Guiyuan_ECU_V1.0_Architecture.md》

本文是现有 HAL GPIO 的增量完善规范，不是重新设计整个 HAL。文中接口、配置和伪代码是拟定实现契约，未声称已经写入仓库或通过编译、实板测试。未确定的 CVM0146 寄存器细节必须依据实际 SDK 和参考手册实现。

## 1. 设计目标及定版决策

HAL GPIO 是归元 ECU 对独立数字 I/O 资源及 MCU 引脚配置的统一硬件接口。上层通过静态 Handle 操作引脚，不需要了解 GPIO 位于 MCU 内部还是外部 I²C 扩展器。外部器件的通信及寄存器操作由独立驱动负责。

| 项目 | V1.0 决策 |
|---|---|
| MCU GPIO | CVM0146 后端完整实现；其他 MCU 可替换平台文件 |
| 外部 GPIO | PCA9555、TCA9539（I²C）；共用寄存器驱动主体，型号差异明确处理 |
| Host | 静态虚拟 GPIO 与输入/中断注入；同一公共 API |
| RS2260 / CD4067 | **不进入 HAL GPIO，也不进入 HAL ADC 的后端枚举**；独立 MUX 器件驱动，由 IoHwAb 统一扫描 |
| 74HCT595 | 仅为未来可能的输出扩展后端，不纳入 V1.0 实现 |
| 注册方式 | 保留 EXPORT_GPIO、Linker Section、类型化 Handle |
| 运行时绑定 | 保留 Ops + Context + 初始化缓存；不做每次访问字符串匹配 |
| PinMux / 电气配置 | 由 HAL GPIO 的 MCU 后端负责，不新建 PINCTRL 框架 |
| 模式 | 保留简洁的 PP0/PP1、IPU/IPD 等；中断模式独立表达 |
| 初始化 | MCU GPIO → I²C → 外部设备 → 外部 GPIO；由 Board 组织 |
| 初始化失败 | 单条失败仍占原位置，无效操作安全拒绝；全局继续启动；增加统计和单条诊断 |
| Read | 返回真实数字引脚电平（统一反相后），失败为 -1 |
| Write / Toggle | 建议定版改为 hal_status_t 返回值，仍保持无效操作不触碰硬件；原有忽略返回值的调用可继续使用 |
| Toggle | 片内使用 PTOR 等硬件能力；外部后端允许非原子翻转，明确限制 |
| I²C 访问 | 首版同步、有限超时；不引入后台写入队列或自动批量调度 |
| 批量能力 | 芯片驱动提供整端口读及掩码写；上层可明确选择快照 |
| 中断 | MCU GPIO 原生硬件中断；外部 INT 为共享变化通知，不伪装成等价硬件边沿 IRQ |
| 低功耗 | GPIO 提供引脚、中断硬件操作；HAL Power 配置 MCU 唤醒；Power Manager 决策 |
| Shell | 保留 hal_gpio_cmd.c；模块内聚、可裁剪 |
| 内存 | 静态分配、容量可配置，不使用 malloc，不为未来功能预分配大量空间 |

非目标：软件消抖、长短按、信号阈值、诊断策略、安全状态决策、模拟采集、MUX 扫描、业务信号 ID、整车休眠策略、动态设备枚举、运行期任意引脚复用重配置。

## 2. 总体架构及依赖

```mermaid
flowchart TB
    APP[Application / Signal]
    IO[IoHwAb / I/O Service]
    DEV[HSD / LSD / CANTRCV / MUX 等器件驱动]
    GPIO[HAL GPIO 公共接口]
    ADC[HAL ADC]
    MCU[GPIO MCU Backend]
    EXT[GPIO External Adapter]
    HOST[GPIO Host Backend]
    PCA[PCA955x 芯片寄存器驱动]
    I2C[HAL I2C]
    APP --> IO
    IO --> GPIO
    IO --> ADC
    IO --> DEV
    DEV --> GPIO
    DEV --> ADC
    GPIO --> MCU
    GPIO --> EXT
    GPIO --> HOST
    EXT --> PCA
    PCA --> I2C
```

图为逻辑依赖，不要求所有器件驱动都使用 ADC。HAL GPIO 公共层不得包含 MCU SDK、I²C 芯片寄存器、IoHwAb、Power Manager 或业务头文件。外部 GPIO Adapter 依赖公共 GPIO 契约及芯片驱动；芯片驱动使用 HAL I2C。TCA9539 的 RESET/INT 是板级已配置的 MCU GPIO；若复位通过 HAL GPIO 执行，应由板级初始化或设备适配层组织，不能依赖尚未就绪的同一扩展器。禁止循环初始化依赖。

### 2.1 采集和控制路径

| 硬件路径 | 归属 |
|---|---|
| MCU GPIO 直连输入/输出 | HAL GPIO |
| PCA9555 / TCA9539 数字输入/输出 | HAL GPIO + External Adapter + PCA955x Driver + HAL I2C |
| 外部数字输入经 RS2260，COM 接 MCU GPIO | IoHwAb Scan + MUX Driver + HAL GPIO（仅 COM 物理引脚） |
| 外部模拟输入经 RS2260，COM 接 ADC | IoHwAb Scan + MUX Driver + HAL ADC |
| 多个 MUX 共用 ABC | IoHwAb 统一调度资源、等待稳定、采样、发布结果 |
| HSD / LSD 电流反馈 | ADC 与器件驱动；IoHwAb 解释信号、执行诊断策略 |
| CAN 收发器 EN / STB | HAL CANTRCV 调用 HAL GPIO |
| GPIO 唤醒 | HAL GPIO 硬件检测 + HAL Power 唤醒路由 + Power Manager 验证 |

HAL GPIO 中删除 `HAL_GPIO_BE_MUX` 和 `hal_gpio_mux_ctx_t`，不得增加 `rs2260_*` 依赖。RS2260 的 A/B/C/INH 和 COM 若为数字引脚，本身可以像普通引脚一样注册。

## 3. 参考源码分析与取舍

### 3.1 当前归元 ECU

- `hal/include/hal_gpio.h`：已有静态描述符、EXPORT_GPIO / EXPORT_GPIO_X、类型化 Handle、mode/alt/invt/xcfg、ops/context；backend 目前列出 ONCHIP/PCA9555/MUX。
- `hal/gpio/hal_gpio.c`：使用 gpio_pins 链接段和 128 项缓存；MCU 解析只发生在初始化阶段；单条失败 ops=NULL 占位，整体继续；目前外部只检查 ops 非空，未执行真实配置。
- `hal/gpio/hal_gpio_cvm014x.c`：解析 PTA/PA 字符串，绑定 SDK Port 对象，配置 MUX、上下拉、开漏、方向、初始电平；输出 set/clear/toggle 使用 SDK 对应接口；Q 类输入与普通输入尚无中断行为差异；xcfg 暂未落地。
- `hal/gpio/hal_gpio_cmd.c`：模块内 Shell 命令；与公共层有重复的链接段边界定义。
- EVB `cfg_gpio.c`：LED、BTN、UART、CAN 和 STB 共 11 条现有注册，应尽量保持兼容。

### 3.2 上传的 ULP 源码

| 文件 | 源码可确认的设计 | 归元 ECU 取舍 |
|---|---|---|
| gpio_ulp.c（55–99、146–197、225–257 行） | MCU 优先初始化；驱动表根据字符串前缀匹配；公共反相；命令 | 采用分阶段初始化；不重复匹配、不把指针转 int、不忽略底层返回值 |
| gpio_pca955x.c（22–96、98–158 行） | 单全局 bus、按地址编号延迟创建芯片、输入更新缓存、GPIO Adapter | 借鉴 Adapter/Driver 分离、整端口采样；改为独立静态实例，不照搬地址表和固定位置字符串解析 |
| pca955x.h（12–32 行） | bus/slave/dir/out；单引脚及整端口接口，输出缓存读 | 采用方向与输出寄存器缓存；区分真实引脚读和输出锁存读 |
| gpio_hc32f030.c（149–164 行） | QPU 配下降沿、QPD 配上升沿 | 说明 Q 类与中断有关；明确独立 IRQ 接口 |
| gpio_CH579.c（106–120 行） | QPU 配低电平、QPD 配高电平 | 不把不同平台行为当成相同语义 |
| gpio_dummy.c（15–82 行） | 内存镜像，可选 set/get 回调；存在动态分配 | Host 使用静态内存，区分输入注入和输出锁存 |
| gpio_hc595.c / 74hct595.h | SPI 移位寄存器及镜像、锁存控制 | 保留未来输出后端可扩展性，本版不实现 |

上传材料没有 `pca955x.c` 和完整 ULP `gpio.h`，不能据此确认其寄存器通信实现、所有 QP 模式原始定义、许可证或完整行为。本设计不是对原始源码的复制移植。

## 4. 目录与编译组织

```text
guiyuan-ecu/
├── hal/
│   ├── include/
│   │   ├── hal_comm.h                    # 现有公共状态码
│   │   ├── hal_gpio.h                    # 公共 GPIO 接口、描述符与宏
│   │   └── hal_i2c.h                     # 独立模块，按实际实现接入
│   ├── gpio/
│   │   ├── hal_gpio.c                    # 注册、绑定、访问、状态、IRQ 分派
│   │   ├── hal_gpio_private.h            # 私有缓存、链接段边界、后端内部声明
│   │   ├── hal_gpio_cvm014x.c            # CVM0146 MCU GPIO / PinMux / IRQ
│   │   ├── hal_gpio_pca955x.c            # 外部 GPIO Adapter
│   │   ├── hal_gpio_pca955x.h            # Adapter Context 与注册便利宏
│   │   ├── hal_gpio_host.c               # Host 替代 MCU 平台后端
│   │   ├── hal_gpio_host.h               # Host 专用注入接口，不进入业务接口
│   │   └── hal_gpio_cmd.c                # Shell
│   └── i2c/                              # HAL I2C 独立建设
├── drivers/
│   └── gpio/
│       ├── pca955x.h                     # PCA9555 / TCA9539 设备实例与寄存器 API
│       └── pca955x.c                     # 共用寄存器操作及差异处理
├── platform/boards/cvm0146_evb/
│   ├── cfg_gpio.c
│   ├── cfg_gpio.h
│   └── board.c
├── project/<bcm>/config/                 # 产品板级配置按实际项目组织
└── tests/                                # Host 测试及 EVB 验证脚本
```

目录只是目标。若当前已有 drivers 约定，服从已有结构；不建立无用空目录。外部 Adapter 和芯片驱动保持相邻、可一起维护，不为层级形式增加转发文件。Shell 保留于 HAL。MCU 平台后端在一个 target 内只链接一个实现，Host 不同时链接 CVM0146 后端。

建议 Kconfig（以现有工程命名规范为准）：

| 选项 | 说明 |
|---|---|
| CONFIG_HAL_GPIO | GPIO 核心 |
| CONFIG_HAL_GPIO_MAX_PINS | 描述符缓存容量；首版可保留默认 128，按产品收缩 |
| CONFIG_HAL_GPIO_PCA955X | PCA9555/TCA9539 Adapter 与芯片驱动；依赖 HAL I2C |
| CONFIG_HAL_GPIO_IRQ | MCU IRQ 支持；不启用时公共操作明确返回 NOT_SUPPORTED |
| CONFIG_HAL_GPIO_CMD | Shell 命令，依赖 Shell |

平台选择复用现有 defconfig / SCons；不为 GPIO 再创建构建系统。Host 由目标选择，IRQ 回调表可按配置裁剪。配置关闭后无无效符号引用、无芯片缓存常驻。

## 5. 公共类型与接口契约

以下为 V1.0 建议声明。实现时保持现有项目名称与公共错误码，不能把示例当作已经存在的 API。`hal_status_t` 使用 `hal_comm.h`；必要时增加具体错误码需先审查已有枚举。公共头文件不包含外部芯片类型。

### 5.1 GPIO 模式

```c
typedef enum {
    HAL_GPIO_AIN,
    HAL_GPIO_DIN,
    HAL_GPIO_IPD,
    HAL_GPIO_IPU,
    HAL_GPIO_PP0,
    HAL_GPIO_PP1,
    HAL_GPIO_OD0,
    HAL_GPIO_OD1,
    HAL_GPIO_AFIN,
    HAL_GPIO_AFPP,
    HAL_GPIO_AFOD,
    HAL_GPIO_AOUT,
    HAL_GPIO_MODE_COUNT
} hal_gpio_mode_t;
```

上面是最终语义清单而非要求立刻重排旧枚举数值。过渡阶段如仍存在 QPD/QPU/QP0/QP1 调用或持久化配置，保留其旧编号，显式迁移调用点；禁止静默将 Q 类映射为普通输入。QPU/QPD 的新设计使用 IPU/IPD 配合独立 IRQ 模式，边沿还是电平由产品明确指定。QP0/QP1 缺少原始完整定义，不能猜测；未迁移前报告 NOT_SUPPORTED。不要把旧枚举的数值区间当作模式分类依据，改为明确的 switch/谓词。

| Mode | 含义 | 可执行公共读写 |
|---|---|---|
| AIN | 模拟输入引脚复用 | 不允许数字读写，采样由 HAL ADC |
| DIN | 数字输入；MCU 无内部上下拉请求 | Read |
| IPD / IPU | 数字输入 + 请求内部下拉/上拉 | Read；硬件能力不符则拒绝配置 |
| PP0 / PP1 | 推挽输出，初始**逻辑** 0/1 | Read、Write、Toggle |
| OD0 / OD1 | 开漏输出，初始逻辑 0/1 | Read、Write、Toggle |
| AFIN / AFPP / AFOD | 外设复用 | 普通 GPIO API 不得改变外设信号；使用对应 HAL |
| AOUT | 模拟输出引脚 | 不允许数字读写；按硬件支持配置 |

对 PCA9555/TCA9539，DIN 表示外部芯片原生数字输入方向，不承诺硬件内部无固定偏置；PCA9555 的固有弱上拉须在板级电气设计中知悉。IPU 只有该具体型号的固有偏置确实满足需求且有明示映射时才支持，默认外部使用 DIN，IPD 不伪装支持。OD/AF/模拟模式不属于这两类芯片的普通能力。

### 5.2 后端类型与描述符

```c
typedef enum {
    HAL_GPIO_BE_ONCHIP = 0,
    HAL_GPIO_BE_EXTERNAL
} hal_gpio_backend_t;

typedef struct hal_gpio_entry hal_gpio_entry_t;
typedef const hal_gpio_entry_t *hal_gpio_handle_t;

typedef enum {
    HAL_GPIO_IRQ_NONE = 0,
    HAL_GPIO_IRQ_RISING,
    HAL_GPIO_IRQ_FALLING,
    HAL_GPIO_IRQ_BOTH,
    HAL_GPIO_IRQ_LOW,
    HAL_GPIO_IRQ_HIGH
} hal_gpio_irq_mode_t;

typedef void (*hal_gpio_irq_callback_t)(hal_gpio_handle_t pin);

/* 后端接受物理电平，反相仅由公共层处理。 */
typedef struct {
    hal_status_t (*config)(const void *ctx,
                           const hal_gpio_entry_t *entry);
    hal_status_t (*write)(const void *ctx, int physical_level);
    int          (*read)(const void *ctx);
    hal_status_t (*toggle)(const void *ctx); /* 可为 NULL */
    bool         (*is_ready)(const void *ctx); /* 可为 NULL */
    hal_status_t (*irq_config)(const void *ctx,
                               hal_gpio_irq_mode_t mode);
    hal_status_t (*irq_enable)(const void *ctx, bool enable);
    hal_status_t (*irq_clear)(const void *ctx);
} hal_gpio_ops_t;

struct hal_gpio_entry {
    const char *bind;
    hal_gpio_mode_t mode;
    uint8_t alt;
    uint8_t invt;
    uint16_t xcfg;
    const char *name;
    hal_gpio_backend_t backend;
    const hal_gpio_ops_t *ops;
    const void *ctx;
};
```

设计说明：保留现有结构字段和顺序，必要时将平台私有 onchip context 移入私有头文件。Host 作为 ONCHIP 的平台替代实现，不需要第三种 backend 枚举。外部芯片型号不进入公共枚举。`config` 在初始化阶段调用，后端依据描述符模式配置电气属性及初始电平；初始逻辑电平到物理电平的转换须使用同一个内部辅助函数或统一计算规则，严禁二次反相。config 不接受临时业务配置；不开放运行时任意方向切换。外部 `is_ready` 用于设备掉线或缓存失同步后的状态查询；MCU 可为 NULL 表示初始化成功即就绪。IRQ Ops 只有支持者填写，公共层维护回调/Handle，平台只负责硬件配置与 IRQ 分发。

为避免大规模改动，若现有 MCU `hal_gpio_onchip_cfg()` 继续负责 parse+config，可作为平台绑定入口，公共层不再二次调用 ops->config；外部则必须调用 config 验证真实配置。最终代码只能有一套配置执行路径，不可重复写初始电平。

### 5.3 公共函数

```c
hal_status_t hal_gpio_init_onchip(void);
hal_status_t hal_gpio_init_external(void);
hal_status_t hal_gpio_init(void); /* 兼容纯片内工程 */

hal_status_t hal_gpio_write(hal_gpio_handle_t pin, int level);
int          hal_gpio_read(hal_gpio_handle_t pin);
hal_status_t hal_gpio_toggle(hal_gpio_handle_t pin);

bool hal_gpio_is_ready(hal_gpio_handle_t pin);

hal_status_t hal_gpio_irq_config(hal_gpio_handle_t pin,
                                 hal_gpio_irq_mode_t mode,
                                 hal_gpio_irq_callback_t callback);
hal_status_t hal_gpio_irq_enable(hal_gpio_handle_t pin);
hal_status_t hal_gpio_irq_disable(hal_gpio_handle_t pin);
hal_status_t hal_gpio_irq_clear(hal_gpio_handle_t pin);
```

| 操作 | 契约 |
|---|---|
| read | 返回逻辑 0、1 或 -1；输出模式也读取真实引脚数字状态，不读输出影子冒充实际电平 |
| write | 0→逻辑低，非 0→逻辑高，保持现有调用兼容；反相后交后端；成功表示本次硬件操作完成（不代表负载动作成功） |
| toggle | 反转输出锁存状态；MCU 硬件原子能力优先；外部在串行所有权下读输出影子并写回 |
| init_onchip | 建立注册表状态，完成片内引脚绑定；允许这些引脚立即使用；外部仍 NOT_INIT |
| init_external | 片内阶段完成且依赖设备已初始化后调用；完成外部绑定；逐条失败局部降级 |
| init | 兼容原纯 MCU 项目，完成片内初始化；如存在外部描述符，要求板级显式执行两阶段，不能误报全部就绪 |
| is_ready | 表示已配置且当前后端允许访问；不发起 I²C，不代表真实负载健康 |

无效或未就绪引脚不得访问硬件：read=-1，write/toggle 返回对应错误并 no-op。向输入、模拟、复用引脚写或 toggle 返回 NOT_SUPPORTED；参数或 Handle 非法返回 PARAM；硬件通信失败保留底层状态码或映射为 HARDWARE/TIMEOUT 等已有错误。外部接口不能吞掉 I²C NACK。原代码 `void` 改 `hal_status_t` 为定版建议：普通语句式旧调用可忽略结果，但函数指针、Ops 初始化器和声明须同步更新。

### 5.4 极性及原子性

```
physical = normalized_logical ^ (invt != 0)
logical  = physical ^ (invt != 0)
```

- 反相 `invt` 在静态描述符配置，初始输出、读、写一致；读取错误先判断，不能将 -1 转换成 1。
- IRQ 的 RISING/FALLING/LOW/HIGH 定义为 **物理电气** 事件，不应用 invt；业务激活/释放语义归上层。回调收到的 Handle 可在允许的上下文读取逻辑状态。
- 现有 MCU PTOR 路径保留；非 MCU 后端 toggle 不承诺硬件原子性。PCA955x Adapter 应实现基于输出锁存缓存的 toggle（而非引脚输入寄存器），避免外部拉低、开漏等情况造成错误。
- 通用 read/write fallback 可仅用于能够保证 read 反映输出锁存的后端。当前 read 被定义为真实引脚采样，不能假定所有未来后端都满足；缺少 toggle 且不满足条件时返回 NOT_SUPPORTED。不为该差异增加复杂能力框架。
- GPIO 输出锁存为 1 时并不保证引脚采样为 1；不能使用 read 验证写事务的成功。

## 6. 静态注册、绑定和内存设计

### 6.1 片内注册保持兼容

```c
EXPORT_GPIO(LED_R, HAL_GPIO_PP1, PTD1, 0);
EXPORT_GPIO(BTN1, HAL_GPIO_IPU, PTA12, 0);
EXPORT_GPIO(CAN0_TX, HAL_GPIO_AFPP, PTE5, 5);
EXPORT_GPIO(CAN0_STB, HAL_GPIO_PP1, PTC1, 0);
```

现有 `EXPORT_GPIO_X(name, mode, bind, alt_func, xcfg_val)` 保留。新增 `EXPORT_GPIO_INV(name, mode, bind, alt_func, invt_val)` 或一个底层全参数宏，由既有宏包装（无需多个重复实现）。普通宏默认 invt=0/xcfg=0。`xcfg` 的位域由对应平台文档定义；V1.0 默认 0，非零配置要么正确应用，要么返回 NOT_SUPPORTED，不得默默忽略。

### 6.2 外部注册

公共注册宏建议：

```c
EXPORT_GPIO_EXT(name, mode, bind_text, invt_val, ops_ptr, ctx_ptr);
```

宏展开生成同一 `gpio_pins` section 的 `const hal_gpio_entry_t gpio_<name>`；backend=EXTERNAL，alt/xcfg 默认 0，bind_text 只用于诊断。Ops 指向静态方法表，ctx 指向静态、生命周期覆盖整个程序的设备引脚 Context。编译期配置不申请内存。

在 `hal_gpio_pca955x.h` 提供便利宏 `EXPORT_GPIO_PCA955X(name, mode, chip_ptr, pin_idx, invt_val)`，展开一个静态 `pca955x_gpio_ctx_t` 加上述公共宏。字符串可通过宏字符串化生成供 Shell 使用，不在运行时解析。chip_ptr 及 pin_idx 必须是静态初始化可用的表达式；pin_idx 0–15 应尽量用编译期断言校验，初始化仍进行运行期边界检查。

```c
/* 产品配置示例，I2C 实例名称以实际工程为准。 */
static pca955x_t exp0 = {
    .cfg = { .bus = &hal_i2c0, .addr7 = 0x20U,
             .variant = PCA955X_VARIANT_PCA9555 }
};
static pca955x_t exp1 = {
    .cfg = { .bus = &hal_i2c1, .addr7 = 0x74U,
             .variant = PCA955X_VARIANT_TCA9539 }
};

EXPORT_GPIO_PCA955X(RELAY_EN, HAL_GPIO_PP0, &exp0, 3, 0);
EXPORT_GPIO_PCA955X(HVAC_MODE_IN1, HAL_GPIO_PP0, &exp1, 5, 0);
EXPORT_GPIO_PCA955X(HVAC_MODE_IN2, HAL_GPIO_PP0, &exp1, 6, 0);
EXPORT_GPIO_PCA955X(EXT_STATUS, HAL_GPIO_DIN, &exp0, 8, 1);
```

上层不需要知道硬件来源：

```c
(void)hal_gpio_write(&gpio_LED_R, 1);
(void)hal_gpio_write(&gpio_HVAC_MODE_IN1, 1);
int state = hal_gpio_read(&gpio_EXT_STATUS);
if (state < 0) {
    /* 上层按输入无效策略处理，禁止把错误当激活信号。 */
}
```

### 6.3 Linker Section 规则

- 保留 AC6/ARMCC、IAR、GCC 已有注册方案；私有头文件统一段边界，不让 Shell 重复维护三套宏。
- GCC/AC6 使用正确 alignment、used 与链接脚本 KEEP/等效机制；IAR 使用 __root 与实际段保留设置。仅有编译器 used 不一定阻止链接器垃圾回收。空 section 也必须可链接或使用明确空表策略。
- 描述符为 const，ROM 中不写；禁止依赖不同编译单元链接顺序。段大小应能被描述符大小整除，段内不能出现意外 padding 或其他对象；Host 64 位布局须实测。
- Handle 保持类型化指针，不强转 int，不采用物理引脚号作为全局业务索引。索引映射只在模块私有实现中使用。不要对任意不相关对象指针执行 C 关系比较/减法；对支持的平坦地址空间使用 uintptr_t 范围及步长对齐验证后推导索引，或通过明确身份匹配。通过链接 map / 测试确认布局前提。
- 重复逻辑符号由链接器报错；重复物理引脚映射须在初始化预检查或构建期配置检查中识别。同一 MCU port/pin 或同一 bus/addr7/pin 不能被两个独立描述符拥有（不支持隐式 alias）。发现冲突时不对冲突资源重复配置，报告相关失败。

### 6.4 运行时缓存

建议最小缓存：ops、ctx、初始化状态与失败码；已有 `s_onchip_ctx[]` 保存解析后的 port/pin。通过段位置索引一对一关联；任何失败描述符都不得挤掉或重排后续项。

```c
typedef enum {
    GPIO_ENTRY_PENDING = 0,
    GPIO_ENTRY_READY,
    GPIO_ENTRY_FAILED
} gpio_entry_state_t;

typedef struct {
    const hal_gpio_ops_t *ops;
    const void *ctx;
    hal_status_t init_result;
    uint8_t state;
} gpio_cache_entry_t;
```

现有 32 位 ABI 下两个指针 8 B + 片内 port/pin 2 B × 128，缓存主体估算约 1280 B（不含其他变量）；新状态字段可能将 cache 项增至约 16 B，128 项时约 2304 B（包含 256 B port/pin 表，不含 IRQ 等）。这些是估算不是 map 文件实测。首先按实际项目调整 MAX_PINS；若确实需要节省 RAM，可拆分失败码/状态数组或合并字段，但不先牺牲类型安全。IRQ 表仅启用时分配。按 EVB、BCM、Host 三目标记录实际 sizeof 与 map，禁止为了降低 RAM 改成每次字符串匹配。

容量不足属于全局结构配置错误：在配置任何引脚前检查总数，返回错误（已有 HAL_ERR_OVERFLOW 等），报告 registered/capacity；不悄悄截断并返回 HAL_OK。普通单条坏引脚不是全局结构错误。

## 7. 初始化生命周期与降级

```mermaid
sequenceDiagram
    participant B as Board
    participant G as HAL GPIO
    participant I as HAL I2C
    participant E as PCA955x Driver
    B->>G: init_onchip()
    Note over G: 注册预检查、片内 GPIO、PinMux
    B->>I: Init + Start (按实际 HAL I2C API)
    B->>E: init(exp0/exp1)
    Note over E: 读寄存器、同步影子，按需要处理 RESET
    B->>G: init_external()
    G->>E: 逐条外部 GPIO config
    B->>G: status / get_pin_status
    Note over B: 关键引脚判定；其他功能可降级运行
```

### 7.1 阶段细节

1. Board 完成 Clock、必要 IRQ 基础设置；GPIO 时钟是否由平台自动使能按 SDK 契约确定。
2. `hal_gpio_init_onchip()` 建立表索引，检查段、容量、重复映射；只绑定 MCU 引脚。配置失败项保留槽位并记录结果；片内已成功的引脚允许立刻访问，不等待外部阶段。
3. Board 初始化 HAL I2C（以及必要的电源、RESET、INT MCU 引脚）。不允许 HAL GPIO Core 自行反向初始化 I²C/SPI/Board。
4. Board 对每个已声明的外部设备执行一次 `pca955x_init()`。初始化失败的芯片不影响其他独立设备的尝试；不能把后续地址全部跳过。型号、7 位地址、总线实例必须合法。
5. `hal_gpio_init_external()` 为每个外部描述符校验 ops/ctx、芯片状态、引脚号和模式，调用 config；成功绑定，失败占位。配置完成后查询状态。按芯片串行操作，避免初始化期读写竞争。
6. Board / IoHwAb 对关键 GPIO 检查就绪情况，决定是否启动相关功能；非关键 GPIO 失败保持降级。禁止 HAL 自行选择灯光、继电器或 ECU 安全策略。

阶段调用必须幂等：成功或已完成的条目不被重复配置，避免再次写初始输出。先调用 external 而 onchip 未初始化返回 NOT_INIT。初始化故障后的重试为显式 Board/设备恢复流程，不通过反复调用全局 init 实现。V1.0 不要求自动重连和无条件恢复输出；若外部设备重新上电，必须重新验证并恢复配置后才能允许访问。

### 7.2 状态数据

```c
typedef struct {
    uint16_t total;      /* 全部已注册描述符 */
    uint16_t ready;      /* 配置成功且后端当前就绪 */
    uint16_t failed;     /* 初始化失败或后端当前失效 */
    uint16_t pending;    /* 未执行所属初始化阶段 */
    uint16_t capacity;   /* 缓存容量 */
    bool onchip_done;
    bool external_done;
} hal_gpio_status_t;

typedef enum {
    HAL_GPIO_PIN_PENDING,
    HAL_GPIO_PIN_READY,
    HAL_GPIO_PIN_FAILED
} hal_gpio_pin_state_t;

typedef struct {
    hal_gpio_pin_state_t state;
    hal_status_t init_result;
} hal_gpio_pin_status_t;

hal_status_t hal_gpio_status(hal_gpio_status_t *out);
hal_status_t hal_gpio_get_pin_status(hal_gpio_handle_t pin,
                                    hal_gpio_pin_status_t *out);
```

正常注册成功后 `total = ready + failed + pending`。容量或段异常时，返回全局错误，不承诺已建立所有逐条状态；仍报告可确定的 total 与 capacity。状态查询不执行总线读写。单条 `init_result` 只表示初始化结果；运行期设备故障的详细原因从芯片 diag 读取，不能把历史成功误当当前 ready。若芯片状态离线或寄存器影子无效，已绑定引脚当前为 FAILED。未初始化 read/write/toggle 拒绝访问。状态只描述软件配置和访问可用性，不代表物理负载安全或器件满足功能安全等级。

## 8. MCU GPIO 与 PinMux 平台实现

### 8.1 绑定、验证

继续沿用 `hal_gpio_onchip_cfg()` 与 CVM0146 SDK 封装。初始化解析 `PTA5`/`PA5`，严格检查完整字符串、有效 port、pin 范围、封装实际引出情况及 ALT 是否合法。CVM0146 的具体 pin/alt 表以参考手册或厂商 PinMux 数据为准；若当前没有可靠封装表，至少实现语法和 SDK 边界校验，并在产品板配置审核/构建检查中确认复用有效性。不能声称仅 pin<=31 就代表物理引脚存在。

`hal_gpio_onchip_init()` 负责平台必要的 GPIO 初始化；缓存中保存 port/pin，read/write 不再解析字符串。SDK 返回状态需要检查；若底层函数为 void，只能验证参数、必要时读回关键寄存器，不能伪造 SDK 的成功结果。平台内部使用原生 Set/Clear/Toggle，不以读改写替代有硬件原子能力的操作。

### 8.2 安全初始化顺序

对 MCU 输出引脚，一般原则：先确保输出未使能（按芯片及当前 Boot 状态），预置物理输出锁存值，设置上下拉/开漏/驱动能力，配置 GPIO 复用，最后使能输出方向。对 AF 引脚，外设输出的安全启用顺序由 Board 和对应 HAL 协同保证；HAL GPIO 只拥有 PORT 配置，不直接启动 PWM、CAN 等外设。

注意：实际 SDK 的写锁存行为、MUX 与 DIR 的联动、Bootloader 跳转遗留状态须实测。不是所有平台都能无条件先切输入；切输入本身也可能造成负载变化。对继电器、高低边控制、电源 EN 等关键输出，要有板级上下拉/驱动使能等硬件保护，并验证冷启动、软件复位、Boot→App 切换和唤醒恢复；不以软件顺序替代硬件安全设计。

### 8.3 高级电气配置

V1.0 保留 xcfg 作为平台扩展入口，而非增加庞大跨 MCU 位域。驱动强度、slew rate、硬件滤波、输入缓冲等由 CVM0146 后端按实际能力实现并注明单位/位定义。默认 0 采用明确的平台默认策略。模拟模式应禁止数字路径；普通 GPIO 与复用模式不可由不同模块重复配置。软件消抖与采样滤波不属于 xcfg。

## 9. PCA9555 / TCA9539 外部 GPIO 详细设计

### 9.1 共用范围与型号差异

参考 TI 官方产品页 [PCA9555](https://www.ti.com/product/PCA9555)、[TCA9539](https://www.ti.com/product/TCA9539)、[TCA9539-Q1](https://www.ti.com/product/TCA9539-Q1)，两类芯片均提供 16 路 GPIO、I²C 接口、输入/输出/方向/极性寄存器及共享 INT 输出，具备共用寄存器驱动的基础。

| 属性 | PCA9555 | TCA9539 / TCA9539-Q1 |
|---|---|---|
| GPIO 数量 | 16（两组 8 位） | 16（两组 8 位） |
| 硬件地址选择 | 3 位，最多 8 个同型号地址 | 2 位，最多 4 个同型号地址 |
| I²C 最大标称速率 | 400 kHz | 400 kHz |
| RESET 引脚 | 无独立 RESET 引脚 | 有 RESET 引脚 |
| 内部 I/O 弱上拉 | PCA9555 具有固定弱上拉，非任意可编程 | 不按 PCA9555 的固定弱上拉能力处理；外部偏置由板级设计保证 |
| INT | 共享开漏变化通知 | 共享开漏变化通知 |
| 通用 GPIO 能力 | 数字输入 / 推挽输出 | 数字输入 / 推挽输出 |

具体订货型号、电压范围、POR 阈值、上电默认寄存器、I²C 地址、时序、复位脉宽和 INT 清除行为必须再核对该型号的数据手册。不能仅凭 PCA/TCA 前缀判断兼容；不能把所有 955x/953x 器件视为同一型号。产品配置的 I²C 速度取总线所有器件和实际电气条件允许的值。

### 9.2 静态设备对象

```c
typedef enum {
    PCA955X_VARIANT_PCA9555 = 0,
    PCA955X_VARIANT_TCA9539
} pca955x_variant_t;

typedef struct {
    hal_i2c_t *bus;
    uint8_t addr7;               /* 完整 7 位 I2C 地址 */
    pca955x_variant_t variant;
} pca955x_cfg_t;

typedef struct {
    pca955x_cfg_t cfg;
    uint16_t direction;          /* 1: input; 0: output */
    uint16_t output;             /* 最后确认的输出锁存寄存器 */
    uint16_t input;              /* 最近一次成功采集的实际输入 */
    time_ms_t input_timestamp;
    bool initialized;
    bool shadow_valid;          /* direction/output 可安全用于 RMW */
    bool input_valid;
    hal_status_t last_error;
    uint32_t i2c_error_count;
} pca955x_t;

typedef struct {
    pca955x_t *chip;
    uint8_t pin;                 /* 0..15; P0.0=0, P1.0=8 */
} pca955x_gpio_ctx_t;
```

以上 `hal_i2c_t` 和 `time_ms_t` 是关联 HAL I2C / Core 的拟定依赖类型，按项目已有实际类型名接入，不为 GPIO 重新定义一套 I²C 设备类型或时基。若公共时基尚未完成，可暂不实现带时间戳的缓存快照能力，不能用不可靠的时间戳冒充有效数据。

每个芯片独立持有 bus、addr7、方向和输出影子。相同地址位于不同 bus 可以并存；同一 bus 上相同地址不允许被声明成两个设备对象。设备表由 Board / 产品配置掌握，不建立固定 32 项全局芯片池，不在芯片驱动中 malloc。INT、RESET GPIO 的绑定及供电时序由 Board 或 Adapter 配置处理，不要求所有实例都有接出的 INT/RESET。

### 9.3 芯片寄存器层接口

```c
hal_status_t pca955x_init(pca955x_t *self);
bool pca955x_is_ready(const pca955x_t *self);

hal_status_t pca955x_config_pin(pca955x_t *self,
                                uint8_t pin,
                                bool output,
                                int initial_physical_level);

hal_status_t pca955x_read_pin(pca955x_t *self,
                              uint8_t pin, int *level);
hal_status_t pca955x_write_pin(pca955x_t *self,
                               uint8_t pin, int level);
hal_status_t pca955x_toggle_pin(pca955x_t *self, uint8_t pin);

hal_status_t pca955x_read_port(pca955x_t *self, uint16_t *value);
hal_status_t pca955x_write_port(pca955x_t *self,
                                uint16_t mask, uint16_t value);
hal_status_t pca955x_get_output_latch(const pca955x_t *self,
                                     uint16_t *value);

hal_status_t pca955x_get_input_snapshot(const pca955x_t *self,
                                        uint16_t *value,
                                        time_ms_t *timestamp);
```

`read_port()` 为同步整芯片输入刷新并返回实测值；`get_input_snapshot()` 只读上一次有效缓存，不发 I²C，禁止无效快照返回成功；`get_output_latch()` 读取最后确认的输出寄存器镜像而非引脚实际电平。`write_port()` 以 mask 限定修改范围，要求所有 mask 位均已配置为输出，不影响其他位。GPIO 单引脚接口直接复用这些基础能力，避免两套独立缓存逻辑。

寄存器组织采用下列常见布局作为实现起点，正式提交前必须逐项与具体芯片数据手册核对，包括指针自增和跨端口访问规则：

| 地址 | 寄存器 | 用途 |
|---|---|---|
| 0x00 / 0x01 | Input Port 0 / 1 | 实际引脚数字采样 |
| 0x02 / 0x03 | Output Port 0 / 1 | 输出锁存器 |
| 0x04 / 0x05 | Polarity Inversion 0 / 1 | 硬件输入极性 |
| 0x06 / 0x07 | Configuration 0 / 1 | 方向（1 输入，0 输出） |

底层统一使用物理电平，Polarity Inversion 保持正常（不反相）。按字节显式组合 `port0 | ((uint16_t)port1 << 8)`，不将 `uint16_t*` 直接强转为总线数据缓冲依赖主机字节序。每笔 I²C 操作须有明确有限超时，并通过 HAL I2C 传递 ACK/NACK/超时等结果。寄存器读如需 repeated START 由 HAL I2C 契约提供，不在 GPIO 自己 bitbang。禁止无限等待 BUSY。

### 9.4 设备初始化及输出安全

`pca955x_init()` 的职责是建立可靠设备状态，不直接使用业务值驱动任意负载。

- 检查 cfg、bus 就绪、addr7 以及型号合法性；地址范围由实际 variant 定义。
- 若产品选择使用 TCA9539 RESET，Board 在安全条件下先完成复位和数据手册要求的等待；不应在每次 `pca955x_init()` 中盲目复位，尤其是 Boot→App 或休眠恢复场景。
- 从芯片读取方向及输出寄存器，建立 shadow；将硬件极性置为正常并验证；输入快照在成功采集前保持无效。
- 若任何关键寄存器读写失败，设备不就绪，全部所属 GPIO 不能访问；独立其他芯片继续初始化。
- 对新配置为输出的 pin，**先写对应 Output 锁存值，成功后再写 Configuration 使其成为输出**。对输入 pin，写方向即可，不擅自改变其他输出。已处于输出状态时，锁存写可能立即改变引脚，必须符合 Board 的初始化目标。
- 未注册 pin 默认不被单引脚配置过程改动；Board 必须明确未使用脚的安全配置及外部偏置，尤其是可能由前一固件保留的输出。若要求所有未用脚置输入，应在明确的设备初始策略中执行，不能暗中覆盖共享引脚。
- 本版逐引脚配置足够；不强制新增复杂的两阶段整芯片批量 commit。若需要整组同时安全启用（例如电机两根控制线），使用掩码写/板级硬件使能，不能依赖逐条注册顺序或跨端口绝对同步。

### 9.5 输出写入与异常一致性

以下为算法伪代码（未绑定实际 HAL I2C API），所有更新在同一芯片的串行所有权下执行：

```c
/* Preconditions: self->initialized && self->shadow_valid;
 * mask only contains configured output pins.
 */
uint16_t next = (uint16_t)((self->output & (uint16_t)~mask)
                          | (value & mask));

if (next == self->output) {
    /* 影子有效，目标已确认，无需重复总线写。 */
    return HAL_OK;
}

status = write_output_registers(self, next, mask);
if (status == HAL_OK) {
    self->output = next;
    return HAL_OK;
}

/* 可能部分字节已经被芯片接收，不能简单回滚软件变量后继续 RMW。 */
self->shadow_valid = false;
self->input_valid = false;
self->last_error = status;
self->i2c_error_count++;
return status;
```

如失败发生在发起事务前且可确定硬件未变化，驱动可以保持 shadow 有效；无法确定时保守作废。方向写、双字节写、RESET 或掉电同样遵循上述原则。芯片状态失效后，后续写不能继续基于不可靠缓存进行 RMW。显式恢复由 Board 或外部设备管理逻辑完成：重新读取硬件、核对配置、根据上层安全策略重新应用允许的目标，成功后恢复访问。V1.0 不引入自动重试状态机，也不默认重放旧输出镜像。

`HAL_OK` 表示 I²C 写事务成功或已确认无需更新；不代表引脚、电路、负载已经达到目标。若一个事务中的多个端口顺序生效，不能宣称 16 位物理同时切换。两个引脚需要严格互锁时，优先硬件互锁或经验证的上层切换序列。

### 9.6 输入读取及快照

`hal_gpio_read()` 对扩展器采用同步真实读取，允许有限阻塞；对 MCU 仍为直接读。外部 read 失败返回 -1，并记录芯片错误；不得将上次值或 0/1 当成新鲜有效值。输入快照无效并不必然使输出影子无效：普通输入读失败且未发生复位/失同步迹象时，可按错误类型保持已确认的输出镜像；设备掉电或状态无法确认则同时使 shadow 失效。

对于 16 路输入，IoHwAb 或器件驱动可以显式调用一次 `pca955x_read_port()`，再读取同一批物理位并应用配置极性。若芯片支持在一个事务读取两个 Input Port，则可将 16 次单引脚事务减少至 1 次整端口事务；不能假设单引脚读取都是免费缓存访问。快照表示两个端口在同一次事务期间的采样，不保证各位在绝对同一时刻采集。

在 IoHwAb 使用缓存时应区分 VALID、INVALID、STALE。采样周期、新鲜度阈值和滤波逻辑由上层定义，采用公共 time_ms_t 和无符号时间差契约。HAL/芯片驱动仅报告采集成功及时间，不决定业务失效策略。

### 9.7 Adapter 的实现职责

`hal_gpio_pca955x.c` 负责：

- 检查 ctx/chip/pin 和模式，调用 `pca955x_config_pin()`；将 PP0/PP1 的逻辑初始值按 invt 转换为物理电平。
- `write()` 调用 `pca955x_write_pin()` 并原样传递状态。
- `read()` 调用 `pca955x_read_pin()`，失败返回 -1；返回的是物理电平，由公共层统一反相。
- `toggle()` 调用 `pca955x_toggle_pin()`，基于可靠的输出影子翻转；不保证硬件原子性。
- `is_ready()` 不发起 I²C，检查设备已初始化、方向与输出影子有效以及访问状态。
- V1.0 外部 pin 的原生逐引脚 IRQ Ops 为 NULL；共享 INT 在第 10 节单独处理。

公共层不得根据 PCA9555/TCA9539 特定地址和寄存器写分支；以后增加新的 GPIO 扩展器，只增加器件驱动和 Ops 适配，不修改公共 backend 枚举。

## 10. GPIO IRQ 及 MCU 唤醒

### 10.1 MCU 原生 IRQ

`hal_gpio_irq_config(pin, mode, cb)` 仅允许已就绪且支持输入中断的物理 GPIO；AIN/AF/不支持的端口返回 NOT_SUPPORTED。配置时保持 IRQ 关闭，设置触发模式，清理符合硬件规则的 pending flag，注册回调后由 `hal_gpio_irq_enable()` 显式使能。NONE 取消配置并清理回调。调用 disable 后不应再产生新的回调；若已有 ISR 在执行，调用者必须遵守平台并发契约，不将其误作同步等待 ISR 完成的屏障。

建议事件路径：

```text
PORT IRQ
  -> 平台 ISR 读取有效且已使能的 pending bits
  -> 按手册规则处理/清除 pending
  -> 根据 port/pin 找到已注册 Handle
  -> 公共 IRQ dispatch 调用对应 callback(pin)
```

仅对已使能的 IRQ 分发，不能误清其他模块拥有的 PORT pending。平台可以维护 port/pin→注册索引的私有表或按 IRQ 配置生成简洁映射；不为每个 GPIO 启动一个 RTOS 任务。ISR 工作有界，不执行 Shell printf、I²C、延时、消抖或应用逻辑。电平中断若条件一直满足可能反复触发，需要根据硬件语义屏蔽、通知上层并显式重新使能。

#### CVM0146 平台验证结果（SDK 2-3 实测）

| 项 | 结论 |
|---|---|
| IRQ 向量 | **PORTA~E 各自独立**：`PORTA_IRQn=53`、`PORTB=54`、`PORTC=55`、`PORTD=56`、`PORTE=57`。不是共享向量，每个端口一个 Handler |
| 触发模式 | `PinsDrv_SetPinIntSel(obj, pin, cfg)`，`cfg` 取值：`PINSDRV_DMA_INT_DISABLED=0x0`（关闭）、`INT_LOGIC_ZERO=0x8`（低电平）、`INT_RISING_EDGE=0x9`、`INT_FALLING_EDGE=0xA`、`INT_EITHER_EDGE=0xB`、`INT_LOGIC_ONE=0xC`（高电平） |
| pending 读取 | `uint32_t PinsDrv_GetPortIntFlag(obj)` 返回**整端口位图**，无单引脚读取接口。ISR 必须用 `pending & 已注册掩码` 限定分发范围 |
| pending 清除 | 单引脚 `PinsDrv_ClearPinIntFlagCmd(obj, pin)` 按位 W1C；整端口 `PinsDrv_ClearPortIntFlagCmd(obj)`。**只用单引脚版本**，避免清掉其他模块拥有的位 |
| 关闭中断 | 写 `PINSDRV_DMA_INT_DISABLED`，无独立 enable 位；`hal_gpio_irq_enable/disable` 通过重写该字段实现 |

由此推导的实现约束：

- 关闭中断 = 写入 DISABLED，而**不是**清 NVIC 使能位。NVIC 的 `PORTA_IRQn` 一旦使能，端口内任何已配置的 pin 都可能触发 ISR；因此 ISR 必须按注册表过滤，未注册的 pending 位既不分发也不清除（属其他模块或误触发，清除会掩盖问题）。
- 电平触发的 HIGH/LOW 在条件持续满足时会反复进入 ISR，软件层需在分发后按上层要求重新使能，不能自旋。
- pending 位图是端口级的，掩码宽度按端口实际引脚数裁剪，不做跨端口假设。

GPIO 回调是 ISR 上下文。FreeRTOS 若需通知任务，由 Runtime 后端封装允许的 FromISR 操作并校验 IRQ 优先级；裸机只记录事件或更新标志。HAL GPIO 不包含 FreeRTOS.h。回调注册、注销和表更新须在中断关闭或其他有效同步条件下进行；不能边配置边并发分发。

### 10.2 外部扩展器 INT

PCA9555/TCA9539 提供共享输入变化通知，不能保证准确捕获每路输入的全部边沿。INT 是开漏输出，需要正确外部上拉并接入 MCU 的原生 GPIO IRQ。外部芯片的输入寄存器读取可能改变 INT 状态，具体清除与重触发规则按型号手册执行。

```text
PCA955x INT -> MCU GPIO IRQ -> ISR 记录 expander_pending
                            -> 公共运行上下文消费 pending
                            -> 读取完整 Input Port、更新 snapshot
                            -> IoHwAb 获取新状态
```

- ISR 只置 pending 或通知调度器，不允许执行 I²C。
- 同一设备只有一个输入采样所有者，统一处理 INT、主动采样、初始基线及 Shell 的诊断读取副作用。不能两个消费者分别读寄存器却期待 INT 状态不受影响。
- 读取结束后根据 INT 当前电平、pending 和硬件规则决定是否再调度；有限处理预算，错误情况下不能持续忙等。
- 多次输入变化可能合并；不能将快照差值称为原始硬件边沿计数。关键脉冲或确定性唤醒必须选择满足要求的硬件路径。
- V1.0 实现整端口变化通知及主循环刷新（在板上 INT 已接出的条件下）；不为扩展器伪造原生逐引脚 IRQ。未来若业务确实需要，可增加明确标识为采样变化通知的上层能力。

### 10.3 低功耗边界

| 模块 | 职责 |
|---|---|
| HAL GPIO | 引脚电气配置、边沿/电平中断、硬件事件状态；按平台能力提供必要的 wakeup pin 相关操作 |
| HAL IRQ | NVIC 优先级、临界区、全局中断控制 |
| HAL Power | MCU 低功耗模式、支持的唤醒路由和唤醒原因寄存器 |
| Power Manager | ECU 休眠仲裁、允许的唤醒源、唤醒验证及恢复流程 |
| IoHwAb | 外部输入有效性、滤波及业务事件发布 |

普通 GPIO IRQ 与深度休眠硬件唤醒不是同一种能力。某个 pin 可配置 IRQ 不代表它能唤醒所有 MCU 低功耗模式。HAL GPIO 不维护整机 wakeup bitmap，不调用 Power Manager 或执行 WFI/STOP；HAL Power 根据 Board 的硬件映射设置 MCU 唤醒路径。唤醒前应确保 GPIO、扩展器供电、INT 电平和 pending 状态满足实际硬件要求；唤醒后根据 RAM/寄存器保持情况决定是否重新配置。若扩展器断电，其 INT 不能假定仍可唤醒 MCU。

GPIO V1.0 完成基础 IRQ 及必要的硬件适配点；具体深度低功耗进入/退出由后续 HAL Power 联合验证，不阻塞 HAL GPIO 的普通功能冻结。若硬件能力尚未确认，明确标为未验证，不宣称已支持。

## 11. 执行上下文、并发及时间约束

| 操作 | MCU GPIO | PCA955x 外部 GPIO |
|---|---|---|
| 初始化 | Board 启动上下文 | Board 启动上下文 |
| read/write/toggle | 正常运行上下文；已验证的原子操作允许 ISR | 主循环/任务上下文；不可在 ISR |
| IRQ 配置 | 初始化或安全同步上下文 | 原生逐引脚接口不支持 |
| INT ISR | 直接事件通知 | 仅记录事件，I²C 放到正常上下文 |
| 状态查询 | 无 I/O | 无 I²C；由串行所有权保证一致性 |

首版延续归元 ECU 单一公共 Runtime 执行上下文：HAL 调试命令、IoHwAb 扫描、PCA955x 访问在同一主循环或同一 FreeRTOS 运行任务执行。芯片方向/输出 RMW 以及 I²C 事务由此串行化；不增加 OS 专用锁。若未来跨任务调用，必须同时解决 I²C 总线串行化和芯片影子 RMW 的原子事务所有权，不能只锁单次 I²C 传输。状态快照与 IRQ 共享标志采用已有安全同步原语；`volatile` 不提供互斥。

禁止在 I²C 传输期间关闭全局中断。HAL IRQ 临界区必须保存并恢复原有屏蔽状态，不能无条件开中断；FreeRTOS 需验证中断优先级和 FromISR 约束。GPIO 模块不得自行在公共代码中加入 `__disable_irq()` / `__set_PRIMASK()` 等平台细节。

阻塞时间由 HAL I2C 事务超时上限决定，所有重试均有界。正常路径避免同一控制周期逐个重复读取同一芯片；由 IoHwAb/设备采样服务合并。不要因为几个 GPIO 调用而阻塞 CAN poll 或整个 BCM 的公共调度。V1.0 不做异步 GPIO 写入；如果台架显示同步 I²C 无法满足任务预算，应在 HAL I2C / 器件调度层新增明确的异步契约，而不是暗中将 `hal_gpio_write()` 改成“仅入队”。

独立硬件自由运行计数是公共时间权威；SysTick/FreeRTOS Tick 只用于调度。Host 使用可控虚拟时间，缓存时间戳或超时逻辑按同一时间类型和模运算规则验证；GPIO 核心不自行实现时间基准。

## 12. Shell 调试及可观测性

保留 `hal_gpio_cmd.c` 与现有命令风格，优先复用 `hal_gpio_find()` / 遍历函数，链接段边界放入私有头文件，不向 Services 暴露缓存。建议新增：

```text
gpio list                  # 列出 name/bind/mode/backend/ready/value（按安全规则读取）
gpio status                # Registered / Ready / Failed / Pending / Capacity
gpio <name>                # 读物理路径对应的逻辑值
gpio <name> 0              # 写逻辑 0，输出明确状态
gpio <name> 1              # 写逻辑 1
gpio <name> t              # Toggle，输出明确状态
gpio diag <name>           # 初始化状态、错误、极性、外部设备状态
```

示例：

```text
> gpio status
Registered : 48
Ready      : 46
Failed     : 1
Pending    : 1
Capacity   : 64

> gpio list
NAME             BIND       MODE   BACKEND   VALUE STATUS
LED_R            PTD1       PP1    MCU       1     READY
CAN0_TX          PTE5       AFPP   MCU       -     READY
HVAC_MODE_IN1    exp1:5     PP0    EXT       0     READY
EXT_STATUS       exp0:8     DIN    EXT       -     FAILED
```

以上输出是格式示例，不是台架实测。PinMux/模拟引脚可以显示配置状态但不调用普通 GPIO read。对外部芯片，`gpio list` 默认不为每个引脚执行 I²C；可显示已有有效快照并标明 cached/stale，或只显示未采样。实时 `gpio <name>` 读取必须在拥有者允许的调试条件下执行，特别是外部 INT 清除副作用。Shell 不吞掉写失败；量产配置裁剪或限制可改变关键输出的命令，避免调试绕过上层所有权。

## 13. Host PC-SIL 设计

Host 作为 MCU 平台实现的替代后端，仍使用相同注册段、Handle、公共层和 Ops。借鉴 ULP Dummy 的内存镜像思想，但不使用动态内存或把输入/输出状态混为一个 bit。

建议维护静态数组：方向/模式、物理输出锁存、物理输入状态、IRQ 模式/使能及 pending。默认状态由注册描述符配置。对输出默认可模拟锁存驱动 pin；测试可独立模拟外部强制电平或开漏状态，避免把读到的电平等同锁存。按需提供 Host-only API：

```c
hal_status_t hal_gpio_host_inject_input(hal_gpio_handle_t pin,
                                        int physical_level);
hal_status_t hal_gpio_host_get_latch(hal_gpio_handle_t pin,
                                     int *physical_level);
void hal_gpio_host_dispatch_irq(void);
```

注入改变物理输入，按配置产生 pending；由测试显式调用 dispatch，保证同一输入序列可重放。Host 的 IRQ 回调应遵守模拟 ISR 的限制，不将同步注入当成真实硬件并发正确性的证明。

PCA955x 在 Host 上优先复用真实 Adapter/寄存器驱动，利用 Host HAL I2C 的寄存器模拟器注入 ACK/NACK、读写超时、部分字节写失败、复位导致 shadow 失效、INT 状态等。不能用只返回 HAL_OK 的假 I²C 证明通信可靠性。若 Host HAL I2C 尚未开发，可先采用测试 fake 实现拟定总线契约，后续替换，不在生产代码中添加大量 `#ifdef HOST`。BareMetal 和 FreeRTOS 使用相同 GPIO 公共实现，只更换 Runtime/平台依赖。

## 14. 当前源码修改清单与实施顺序

下表针对第 3 节确认的现有源码，未基于未审查的后续仓库提交。Codex 开始时应先核对当前 HEAD，避免覆盖用户已完成的修复。

| 编号 | 优先级 | 工作项 | 验收目标 |
|---|---|---|---|
| GPIO-01 | P0 | 移除 MUX 后端类型与 Context，新增通用 EXTERNAL | 公共 GPIO 不包含 RS2260/MUX 依赖 |
| GPIO-02 | P0 | 统一注册段私有边界及 Handle 校验 | AC6/GCC/IAR 支持按目标验证，Host 无指针截断 |
| GPIO-03 | P0 | 分阶段初始化、容量预检、失败占位与状态查询 | 错误单条不影响独立引脚，容量错误不可隐藏 |
| GPIO-04 | P0 | 统一 modes、invt/xcfg、方向权限 | 正确初始电平、禁止误写输入/AF；Q 类不再静默退化 |
| GPIO-05 | P0 | Write/Toggle 状态契约及 Ops 调整 | 底层错误可观测，现有片内调用兼容 |
| GPIO-06 | P0 | CVM0146 安全配置顺序及边界校验 | LED/BTN/UART/CAN STB 原有功能回归，关键输出上电无额外毛刺 |
| GPIO-07 | P0 | HAL I2C 同步寄存器事务前置能力 | 7 位地址、有限超时、错误传递；GPIO 不重复实现 I²C |
| GPIO-08 | P0 | PCA955x 芯片驱动与外部 Adapter、静态实例宏 | PCA9555/TCA9539 可独立读写、多实例/多 bus |
| GPIO-09 | P0 | 方向、锁存缓存与失同步处理 | 失败不虚报成功，不基于无效影子 RMW |
| GPIO-10 | P1 | MCU IRQ config/enable/disable/clear/dispatch | 边沿/电平按硬件能力实现，无效能力明确返回 |
| GPIO-11 | P1 | 外部 INT deferred 刷新与快照 | ISR 无 I²C；采样失败与过期可识别 |
| GPIO-12 | P1 | Shell 状态与命令更新，裁剪 | 输出与状态一致，命令不越权 |
| GPIO-13 | P0 | Host fake、BareMetal/FreeRTOS 验证 | 公共 API 一致，回归与故障注入通过 |
| GPIO-14 | P1 | RAM/Flash、I²C 最坏时延、文档 | 有可核验实测，未验证能力如实标明 |

建议阶段划分：

- **G0：片内 GPIO 收敛。** 完成 GPIO-01～06、状态、Shell 基础与 EVB 回归。此阶段无需等待外部芯片驱动完成。
- **G1：HAL I2C 前置。** 有独立可验证 I²C 控制器驱动、扫描/NACK/超时等测试，再进入扩展器开发。若当前 I²C 尚未完成，不伪造接口工作。
- **G2：外部 GPIO。** 完成静态实例、真实配置、读写、缓存、双芯片/双总线以及异常降级。
- **G3：IRQ / Host / 完整验证。** MCU IRQ、外部 INT、Host 注入与三个运行目标的回归，核算资源和时延。
- **G4：冻结 V1.0。** 更新 API 文档、能力矩阵、测试报告。深度低功耗的联合验收可随后随 HAL Power 完成，单独记录待验项。

每阶段只修改必要文件，不同时重构 CAN、UART、Runtime 和其他 HAL。依赖接口的必要修改单独提交。前一阶段通过后再引入后续功能；不以大量 TODO 空壳代替驱动。

## 15. 定版验收清单

下列项目为待执行测试，不代表已经通过。测试须记录固件提交、编译器、target、板型/芯片料号、配置、步骤、期望结果和实际结果。P0 失败禁止冻结完整 V1.0；硬件不具备的可选能力标记 N/A 并说明依据。

### 15.1 公共层与注册

- [ ] T01：原 EVB 11 条 GPIO 注册均存在，跨编译单元 Handle 正常，段未被链接裁剪。
- [ ] T02：NULL、非注册指针、非描述符对齐位置、未初始化 Handle 均安全拒绝。
- [ ] T03：MAX_PINS 边界值成功，超容量在触碰硬件前明确失败；空注册表行为明确。
- [ ] T04：非法 bind、port/pin/ALT、重复物理映射逐条报告，不破坏独立有效引脚。
- [ ] T05：局部配置失败不阻止启动，ready/failed/pending 数量正确，失败 Handle 不执行操作。
- [ ] T06：onchip 先就绪，external pending；重复初始化不重新写输出；顺序错误明确返回。
- [ ] T07：invt 对初始、读、写一致，错误 -1 不被转换为有效逻辑值。
- [ ] T08：AIN/AF/输入不可被普通 write/toggle 改动；不支持的模式/xcfg/IRQ 明确报告。

### 15.2 MCU 与外部芯片

- [ ] T09：PP0/PP1、DIN/IPU/IPD、OD、AF 等实际支持模式逐项检查；CVM0146 set/clear/toggle 寄存器路径验证。
- [ ] T10：关键输出在冷启动、复位、Boot→App 的波形满足板级安全要求；明确测量条件和允许毛刺上限。
- [ ] T11：原 LED/BTN、CAN STB、UART/CAN PinMux 功能回归，其他 HAL 未被 GPIO 修改破坏。
- [ ] T12：PCA9555、TCA9539 实际料号分别验证输入、推挽输出、方向和极性；检查 7 位地址及 0/7/8/15 pin 边界。
- [ ] T13：同 bus 不同地址、不同 bus 相同地址均可访问；重复 bus/addr 配置拒绝。
- [ ] T14：多个 pin 连续写不破坏其他输出；未确认 shadow 时不得跳过总线写或执行 RMW。
- [ ] T15：输出锁存先于新输出方向使能，实测无非预期负载动作；外部 toggle 明确非原子。
- [ ] T16：输入寄存器读真实引脚，输出锁存查询另有接口；模拟输出被外部拉低时两者不混淆。
- [ ] T17：断开 I²C/错误地址/NACK/超时/部分写失败均返回错误；失败设备不拖垮独立设备启动。
- [ ] T18：扩展器 RESET、重新供电或故障恢复后，shadow 和 snapshot 有效性正确，未经验证不重放旧输出。
- [ ] T19：整端口采样/掩码写正确，输入快照在采样失败时无效；记录单次事务和最坏延时。

### 15.3 IRQ、运行目标与资源

- [ ] T20：MCU 上升/下降/双边沿及硬件支持的电平触发；清 pending、disable、重新 enable 行为符合契约。
- [ ] T21：外部 INT 正常触发，ISR 不做 I²C；多个变化合并、持续低电平和读失败不导致死循环（INT 接出时必测）。
- [ ] T22：Host 静态输入注入、输出锁存、IRQ 确定性分发及 I²C 故障注入回归。
- [ ] T23：BareMetal、FreeRTOS、Host 三目标构建、运行；FreeRTOS ISR 优先级验证，GPIO 公共层无 OS/SDK 直接依赖。
- [ ] T24：Shell 状态可查、错误可见、AF 引脚不会被误写、调试命令可裁剪；外部诊断读取副作用受控。
- [ ] T25：Flash/RAM/map 实测；GPIO 缓存按配置容量分配；PCA955x 只为实际实例分配内存；无动态申请。
- [ ] T26：满负载典型控制周期验证，I²C 有限超时不导致公共调度不可接受的延迟；阈值由产品任务预算确定。
- [ ] T27：与 HAL Power 联合验证支持的唤醒源（后续联合验收，不作为当前普通 GPIO 功能已通过的声明）。

### 15.4 发布标准

- 接口冻结：公共头文件、参数、返回值、上下文、初始化顺序、极性、中断、失败语义全部写清楚。
- 范围冻结：MCU GPIO、PCA9555、TCA9539、Host；不含 RS2260、业务输入扫描、ECU 低功耗策略；不含 74HCT595 实现。
- 完整 V1.0 至少需要片内回归、两个真实型号外部芯片验证及三个运行目标测试。没有对应硬件时只能标为已实现待台架验证或片内阶段通过，不得宣布完整 V1.0 已验收。
- 不以示例寄存器读写正常、编译零错误、Shell 能显示数据替代并发/故障/安全电平测试。功能安全目标仍需要独立系统论证。

## 16. Codex 执行要求

1. 先读取仓库当前 HAL GPIO、Board、Kconfig、SCons、链接脚本、HAL I2C、HAL IRQ 及现有测试，记录当前 HEAD 和与本文差异。
2. 保留静态注册、Handle、Ops/Context 和初始化绑定缓存；不增加动态设备注册框架、不引入 RTOS 依赖到 GPIO Core、不为未来设备改造整个工程。
3. 保留单条失败降级，新增可观测出口；不要以“提高健壮性”为由将普通引脚错误一律升级为全局启动失败。容量、段布局错误单独明确处理。
4. MCU 原子 Toggle 保留。外部 Toggle 使用非原子锁存器 RMW 并说明串行约束。不要试图将 I²C GPIO 宣称为 ISR 安全或硬件原子。
5. 外部 GPIO 只支持真正 GPIO 扩展器。RS2260 的移除只涉及 GPIO 中已有声明/引用，不在本任务实现新的 MUX 或 IoHwAb 框架。
6. 避免修改所有已有 `EXPORT_GPIO()` 调用；新宏包装既有宏即可。只有确有必要的 Q 类、权限或返回类型迁移才修改调用点，逐项说明。
7. 先执行片内回归再加入 PCA955x；外部寄存器驱动使用 HAL I2C，不直接调用 CVM SDK 或 ULP 私有代码。
8. 每个阶段提交包含变更、测试结果、失败项和下一阶段依赖；实际没有硬件或 SDK 支持时如实记录。不得以假回调、永远返回 HAL_OK 或未编译示例作为完成依据。
9. 最终提供 public API 文档、配置示例、能力矩阵、测试报告、Flash/RAM 与已知限制。对本文示例 API 命名和已有工程不同之处，保持现有规范并记录映射，不引入无谓同义接口。

## 17. 参考与尚待确认事项

### 17.1 参考资料

- 归元 ECU 当前基线：[hal_gpio.h](https://github.com/binbinqb/guiyuan-ecu/blob/b09c30af4ce0e3571931bc210acfa6ee87da3254/hal/include/hal_gpio.h)、[hal_gpio.c](https://github.com/binbinqb/guiyuan-ecu/blob/b09c30af4ce0e3571931bc210acfa6ee87da3254/hal/gpio/hal_gpio.c)、[hal_gpio_cvm014x.c](https://github.com/binbinqb/guiyuan-ecu/blob/b09c30af4ce0e3571931bc210acfa6ee87da3254/hal/gpio/hal_gpio_cvm014x.c)。
- 用户提供 ULP 文件：gpio_ulp.c、gpio_pca955x.c、pca955x.h、gpio_dummy.c、gpio_hc32f030.c、gpio_CH579.c、gpio_hc595.c、74hct595.h。分析依据见第 3 节。
- TI PCA9555：[产品页及数据手册入口](https://www.ti.com/product/PCA9555)。
- TI TCA9539：[产品页及数据手册入口](https://www.ti.com/product/TCA9539)。
- TI TCA9539-Q1：[车规型号产品页及数据手册入口](https://www.ti.com/product/TCA9539-Q1)。
- NXP PCA9555：[器件资料入口](https://www.nxp.com/products/PCA9555N)。

### 17.2 本规范采用的新增工程决策

以下是为收敛 V1.0 给出的设计选择，而不是声称用户此前逐条批准或已经实现：Write/Toggle 返回状态；独立 IRQ 模式；read 统一真实电平、锁存查询分离；PCA955x 同步写及显式快照；外部 INT 不模拟原生逐引脚 IRQ；不开放任意动态 reconfigure；默认由单一 Runtime 上下文串行拥有 I²C GPIO；异常后显式恢复而非自动重放输出。保留用户已经明确的降级、非原子外部 Toggle、模块内 Shell 等原则。定版实施前如需修改上述选择，先修改接口契约再修改代码。

### 17.3 待验证项

- CVM0146 具体封装、ALT、PORT IRQ、GPIO 时钟、输入滤波、驱动强度、低功耗保留与唤醒路由以厂商 SDK/手册和实板为准。
- ULP `pca955x.c` 与 `gpio.h` 未提供，不能核实其底层实现及全部 Q 类定义；未进行参考源码许可证审计。
- PCA9555/TCA9539 的最终选型、板上 RESET/INT 接法、硬件安全偏置、I²C 事务方式及实际时延须结合产品确认。
- 公共 HAL I2C 及权威硬件时基的实际现状应在 G1 前核查；本文中的拟定类型、宏和伪代码未独立编译。
- 当前未修改仓库、未执行 EVB/Host/FreeRTOS 或示波器测试，RAM 数据为结构估算。

## 18. 最终总结

```text
HAL GPIO = 静态引脚注册 + 初始化绑定 + 类型化 Handle
         + MCU GPIO / 外部 GPIO Adapter / Host 后端
         + 统一读写、极性、状态、原生中断及模块内 Shell

PCA955x Driver = 静态芯片实例 + HAL I2C + 寄存器操作
               + 方向/输出锁存缓存 + 输入快照 + 错误可见性

MUX Driver = 通道选通与器件控制
IoHwAb = 信号扫描、解释、消抖、滤波、诊断、业务通道映射
HAL Power = MCU 低功耗执行与硬件唤醒路由
Power Manager = ECU 休眠与唤醒策略
```

保留现有设计的轻量、内聚、可移植和可降级特性。任何新增 GPIO 扩展芯片只需要新的器件驱动和 Ops/Context 适配，而不要求公共 GPIO 核心认识新型号；任何新增 BCM 业务信号只需要 IoHwAb/产品配置变化，而不要求 HAL 认识业务含义。以此作为 HAL GPIO V1.0 的定版边界。
