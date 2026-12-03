# 归元 ECU — HAL Timer & HAL PWM V1.0 详细设计

## 1. 设计原则及职责

Timer、PWM、ICU/OC 联合设计但保留 `hal_timer.h`、`hal_pwm.h` 独立接口。Timer 负责计数、周期事件、比较/捕获；PWM 负责周期波形、占空比、极性及安全输出；ICU/OC 作为 Timer 功能，不另建独立公共模块。ADC/PDB 可消耗 Timer 触发资源，不反向控制共享计数器。软件周期任务、超时调度属于 Core/Runtime；鼓风机闭环、灯光调光属于 IoHwAb/Application。V1.0 不做通用电机控制、高级互补 PWM/死区/故障刹车，除非实际产品确认要求；具体硬件能力不能靠名称推断。

## 2. 资源模型与目录

`hal/timer/hal_timer_cvm014x.c`、`hal_timer_cmd.c`、`hal_timer_host.c`；`hal/pwm/hal_pwm_cvm014x.c`、`hal_pwm_cmd.c`、`hal_pwm_host.c`；板级 `cfg_timer.c`、`cfg_pwm.c`。Board 配置每个 counter domain 的 owner、clock、prescaler、period/width、direction、channel、trigger 路由、IRQ 与 DMA 私有资源。PWM channel 可以共享 counter，只在共同周期/分频/计数模式相容时允许；所有共享周期由唯一 owner 配置，任意通道不得单独修改公共计数基准。若需要不同 PWM 频率，分配独立 counter 或实际支持独立频率的硬件通道。捕获与 PWM 同 counter 仅在明确回绕、边沿及周期相容时允许。权威 timebase 独占，其他模块不得 reset、stop、改变频率。

| 资源类别 | 所有者 | 约束 |
|---|---|---|
| 系统自由运行计数器 | Core Time / HAL Timer | 独占，不由普通 Timer API 操作 |
| 周期/比较事件 | HAL Timer | 配置不可改变 timebase |
| 捕获通道 | HAL Timer | 保证边沿计数与溢出处理 |
| PWM counter/channel | HAL PWM | 共用周期由板级唯一 owner 管理 |
| ADC trigger | HAL ADC 私有触发配置 | 可引用静态分配 Timer，不重复初始化 |

## 3. Timer 接口（与 System HAL 保持一致）

```c
typedef struct {
    uint32_t freq_hz;
    uint8_t counter_bits;
} hal_timer_counter_info_t;
hal_status_t hal_timer_timebase_init(void);
hal_status_t hal_timer_timebase_get_info(hal_timer_counter_info_t *info);
uint32_t hal_timer_timebase_raw(void);

typedef struct hal_timer hal_timer_t;
typedef uint16_t hal_timer_channel_t;
typedef void (*hal_timer_event_cb_t)(hal_timer_t *self,
    hal_timer_channel_t channel, uint32_t timestamp_raw, void *user);
hal_status_t hal_timer_init(hal_timer_t *self);
hal_status_t hal_timer_start(hal_timer_t *self);
hal_status_t hal_timer_stop(hal_timer_t *self);
hal_status_t hal_timer_get_counter(hal_timer_t *self, uint32_t *count);
hal_status_t hal_timer_set_event_callback(hal_timer_t *self,
    hal_timer_channel_t channel, hal_timer_event_cb_t cb, void *user);
```

周期/比较模式由静态配置绑定；公共通用 Timer 不允许访问 timebase 资源对象。统一计数值与位宽，明确计数方向；timebase 返回归一化递增 raw，不依赖 IRQ；其他 timer 若采用 up/down 模式需在平台声明其周期/方向语义，不直接用于 Core。事件回调如硬件 ISR 执行，必须短小、不阻塞，登记时 IRQ 已禁止，清 pending 后开；不支持相应通道返回 NOT_SUPPORTED。事件通知不是软件周期调度器，漏计/溢出按能力报告。周期量化误差由实际配置返回或诊断，计数公式依据硬件实际分频和 reload 规则。禁止以 0 作为非法除数；用 64bit 计算并检验寄存器范围。

## 4. 输入捕获（ICU）

```c
typedef enum { HAL_TIMER_EDGE_RISING=0, HAL_TIMER_EDGE_FALLING,
               HAL_TIMER_EDGE_BOTH } hal_timer_edge_t;
typedef struct {
    uint32_t counter;  /* 本捕获计数域，不等同 timebase raw */
    hal_timer_edge_t edge;
    uint32_t sequence;
} hal_timer_capture_t;
hal_status_t hal_timer_capture_start(hal_timer_t *self,
    hal_timer_channel_t channel, hal_timer_edge_t edge);
hal_status_t hal_timer_capture_stop(hal_timer_t *self, hal_timer_channel_t channel);
hal_status_t hal_timer_capture_read(hal_timer_t *self,
    hal_timer_channel_t channel, hal_timer_capture_t *capture);
```

硬件捕获寄存器中的边沿计数进入小静态队列，ISR 只读并清旗标。read 非阻塞，无数据 NO_DATA；溢出丢新并记录序号缺口，若不能区分丢失则报告 overrun 使结果失效。频率/占空比由捕获计数差计算：已知计数频率 F、周期差 Δ、脉宽差 d，则 f=F/Δ，duty=d/Δ；须确认捕获时间序列、回绕周期和是否发生丢边沿。若最大信号周期可能超一次计数回绕，使用经验证的硬件扩展/overflow 计数或拒绝该范围；不能盲用 `uint32_t` 模差处理任意多次回绕。GPIO IRQ 软件读时间不伪装为硬件 capture。停止单通道不关闭其他通道的公共 counter。

## 5. PWM 配置与 API

每输出通道一个静态 `hal_pwm_t`，绑定 counter/channel、频率、极性、启动占空比、停止安全逻辑电平、更新方式；频率配置单位 Hz，duty 使用万分比 0..10000（整数，不用 float）；active_high 描述物理有效电平，0% 恒不有效、100% 恒有效。安全电平由 Board 原理图及产品需求决定，不假设 0V 总是安全。禁止无意中与 GPIO runtime 写同一 PinMux。

```c
typedef struct hal_pwm hal_pwm_t;
#define HAL_PWM_DUTY_MAX 10000U
typedef struct {
    uint32_t requested_hz;
    uint32_t actual_hz;
    uint16_t requested_duty;
    uint16_t applied_duty;
    bool running;
    bool pending_update;
} hal_pwm_status_t;
hal_status_t hal_pwm_init(hal_pwm_t *self);
hal_status_t hal_pwm_start(hal_pwm_t *self);
hal_status_t hal_pwm_stop(hal_pwm_t *self);
hal_status_t hal_pwm_set_duty(hal_pwm_t *self, uint16_t duty);
hal_status_t hal_pwm_set_freq(hal_pwm_t *self, uint32_t hz);
hal_status_t hal_pwm_get_status(hal_pwm_t *self, hal_pwm_status_t *status);
```

`set_duty()` HAL_OK 表示合法目标值已提交至硬件/影子，若硬件在周期边界加载则 pending_update 为真，状态必须区分请求与已应用。若不能观察加载时刻，不提供伪精确 applied_duty，采用明确有效标志；实现时据硬件完善结构。运行中多次 duty 更新允许最后值覆盖尚未加载的目标，PWM 不是逐请求确认队列；需要逐次波形由独立器件功能实现。`set_freq()` 首版仅在通道及其共享 counter 全停止、调用者拥有频率配置权时支持；否则 BUSY/NOT_SUPPORTED。频率 0 或越界返回现有 HAL_ERR_PWM_FREQ_INVALID，占空比越界 HAL_ERR_PWM_DUTY_INVALID。频率和 duty 量化：依据 edge/center aligned 及实际 reload 公式计算 period counts，比较值采用 64bit 乘法与明确舍入，验证可实现分辨率；0%/100% 需根据硬件特殊模式强制电平，不能用可能溢出 compare 或窄毛刺伪装。SDK 勘误中的禁区必须拒绝或采用经验证的硬件方案。

## 6. 启停、更新与低功耗

启动：先确保安全引脚电平 -> 配置 clock/counter/compare/极性 -> 清旗标 -> 准备 shadow -> 切换复用并按硬件安全次序使能输出。停止：先禁输出/切安全态，再按资源所有权停通道/计数器；不得停止他人计数器。PWM 的逻辑 0/1 与 HAL GPIO `invt` 不能双重取反。切换频率/clock 时必须停止不兼容输出，不能制造无意全占空脉冲。HAL Power 不直接执行业务输出策略；IoHwAb 先指定安全态并停止，恢复后重新配置，只有上层许可才 start。故障（时钟丢失、驱动故障）状态可观测，硬件无法安全保证时依赖经验证的外部安全电路及系统策略。

## 7. 验收

| ID | 验收 |
|---|---|
| TMR-01 | 独占 timebase 原始读取、频率/宽度/回绕、无 SysTick 依赖 |
| TMR-02 | 普通 timer 周期、比较、stop/start、IRQ pending 处理 |
| TMR-03 | 捕获上/下沿、溢出、丢边沿、频率/占空比测量与参考仪器对比 |
| TMR-04 | ADC trigger 与 timer 资源、共享计数器冲突拒绝 |
| PWM-01 | 频率、分辨率、极性、0/100%、非法配置 |
| PWM-02 | duty 动态更新、周期边界、无意窄脉冲检查 |
| PWM-03 | 共享 counter 多 channel、不同频率冲突、独立启停 |
| PWM-04 | 上电、复位、停机、唤醒安全电平和输出恢复 |
| PWM-05 | Host 计数/捕获/更新仿真，三目标编译及真实示波器/负载测试 |

Shell `timer list/diag`、`pwm list/status`；调试写入须经所有者释放。实施前核对 CVM0146 LPIT/MFT/PWMLITE/PDB 实际资源、位宽、时钟及输出控制，不假设其他 MCU 的通道和寄存器结构。
