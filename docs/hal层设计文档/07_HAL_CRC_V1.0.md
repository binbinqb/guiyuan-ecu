# 归元 ECU — HAL CRC V1.0 详细设计

## 1. 范围

为 Bootloader、Flash 镜像、NvM 数据及其他需要 CRC 的模块提供统一字节流校验。CRC 是非密码学错误检测，不提供真实性或防篡改保证；升级签名与安全验证由 Boot/上层独立实现。允许 MCU 硬件加速或 Host/无硬件时软件计算，结果必须逐位一致。硬件 CRC 是否存在、支持的参数、访问宽度、门控和复位行为须查实际 CVM0146 SDK。不能为了提供硬件接口虚构能力。

## 2. 数据模型及接口

```c
typedef struct {
    uint8_t width;      /* V1.0: 8,16,32，其他宽度拒绝 */
    uint32_t poly;      /* 正向多项式，不含最高次项 */
    uint32_t init;
    uint32_t xorout;
    bool refin;
    bool refout;
} hal_crc_cfg_t;
typedef struct {
    hal_crc_cfg_t cfg;
    uint32_t state;
    bool active;
} hal_crc_ctx_t;

hal_status_t hal_crc_init(void);
hal_status_t hal_crc_begin(hal_crc_ctx_t *ctx, const hal_crc_cfg_t *cfg);
hal_status_t hal_crc_update(hal_crc_ctx_t *ctx, const void *buf, uint32_t len);
hal_status_t hal_crc_finish(hal_crc_ctx_t *ctx, uint32_t *result);
hal_status_t hal_crc_compute(const hal_crc_cfg_t *cfg,
    const void *buf, uint32_t len, uint32_t *result);
```

算法参数以数学定义为唯一依据：每字节按内存顺序输入；正向 MSB-first 内部状态，refin=true 时先反转每个输入字节，refout=true 时最终反转 width 位，再 xorout，结果限制在 width 位。初值、poly、xorout 必须落在有效位宽，poly 非零且常数项为 1；width=32 的 mask 单独处理，不左移 32 位。更新 0 字节允许 NULL，不改变状态。finish 结束该 context；未 begin 的 update/finish 拒绝。结果是无符号数学数值，不隐含总线字节序；器件协议/镜像格式负责序列化。调用者提供静态或栈 context，不 malloc。

## 3. 软件参考算法和标准向量

软件实现优先采用小型逐 bit 参考算法，后续按性能需要增加静态 LUT，不引入无必要 RAM 表。实现要用无符号运算，避免 C 整数提升导致未定义行为。

```text
r = init & mask
for byte in input order:
    b = refin ? reverse8(byte) : byte
    r = r XOR (b << (width - 8))
    repeat 8 times:
        carry = r & top_bit
        r = (r << 1) & mask
        if carry: r = r XOR poly
return ((refout ? reverse_width(r) : r) XOR xorout) & mask
```

| 名称 | width | poly | init | refin/refout | xorout | ASCII `123456789` |
|---|---:|---|---|---|---|---|
| CRC-8/SMBUS | 8 | 0x07 | 0x00 | false/false | 0x00 | 0xF4 |
| CRC-16/IBM-3740 | 16 | 0x1021 | 0xFFFF | false/false | 0x0000 | 0x29B1 |
| CRC-16/ARC | 16 | 0x8005 | 0x0000 | true/true | 0x0000 | 0xBB3D |
| CRC-32/ISO-HDLC | 32 | 0x04C11DB7 | 0xFFFFFFFF | true/true | 0xFFFFFFFF | 0xCBF43926 |
| CRC-32C/ISCSI | 32 | 0x1EDC6F41 | 0xFFFFFFFF | true/true | 0xFFFFFFFF | 0xE3069283 |

参数定义可对照 [CRC RevEng Catalogue](https://reveng.sourceforge.io/crc-catalogue/all.htm)。CRC-32 的反射多项式形式不是公共 cfg 的 poly 输入形式；不要将 0xEDB88320 与 0x04C11DB7 混用。Boot 和 APP 的镜像格式明确算法、覆盖地址范围、是否排除 CRC 字段、空白字节及字节序，HAL 不决定镜像布局。

## 4. 硬件后端及并发

`hal/crc/hal_crc.c` 保存软件参考与 API；`hal_crc_cvm014x.c` 按需加速、`hal_crc_cmd.c` 自检、Host 复用软件。硬件一般为共享 singleton，不能让多个 context 同时修改寄存器。优先在单次 compute 或可保存/恢复中间原始状态的 update 中短时独占硬件；若无法证明分段一致，流式走软件，禁止保持全局硬件锁跨多个调用或回调。硬件只支持部分参数时明确使用软件等价后端，若产品明确要求硬件专用则返回 NOT_SUPPORTED；记录 backend 类型。确认字节/半字/字写入的位序、refin/refout、初值、结果寄存器异或、最后尾字节、端序、非对齐 buffer，不能将 32bit CPU 字写入顺序当作原始字节顺序。避免关中断覆盖长镜像扫描；多任务用独占/软件后备，不从 ISR 调用长计算。硬件 busy、clock 失败时不得返回伪结果；需要回退须从明确保存的原始状态重新计算，不重复输入。休眠前完成硬件访问；软件 context 保持与否由 RAM 保持能力决定；复位不恢复未持久化 CRC context。

## 5. 验收

| ID | 验收 |
|---|---|
| CRC-01 | 五种向量均匹配；非法宽度、poly、NULL、生命周期拒绝 |
| CRC-02 | 空输入、任意切片（含 0 长度）、非对齐 buffer 和尾字节与参考一致 |
| CRC-03 | 软件/硬件（若支持）交叉验证随机数据、反射/非反射、分段状态 |
| CRC-04 | 多 context 交替、共享硬件忙、异常后无状态污染 |
| CRC-05 | Boot/APP 对同一镜像计算一致；改变单字节被检测，不声称认证 |
| CRC-06 | 三目标构建；实测大块数据吞吐及 WDG/Runtime 预算 |

Shell `crc selftest`、`crc diag`，默认不允许任意内存地址读取。先实现软件参考和 Host 向量，核实硬件再接加速。V1.0 不强制硬件不存在的算法由硬件实现。
