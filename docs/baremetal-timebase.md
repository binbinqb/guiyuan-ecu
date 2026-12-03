# CVM0146 裸机时间与系统监测

适用工程为 cvm0146_can_diag。Board 在看门狗和外设初始化前锁存复位原因。时钟配置表经参数和重复项检查后，先配置共享分频，再配置外设。CMU 监测 PLL、FIRC 和 SOSC，以 SIRC 为参考，EVB 采用厂商示例的 5000 周期窗口和 5% 偏差，故障通过轮询读取。系统启动后可用 `sys` 和 `cmu` 查询。

## 裸机时间资源

CVM0146 裸机工程以 1 ms 周期运行 SysTick。中断按配置周期累计毫秒数，Runtime、Shell 和 CAN 接收时间戳读取同一个 32 位计数。微秒短延时读取 SysTick 当前值。毫秒超时使用无符号差值处理回绕，需要 SysTick 中断能够执行。多个节拍在中断屏蔽期间合并时，软件时间会少计。

Host 通过调用 `time_tick()` 模拟节拍。可用 C11 编译器运行周期累加和回绕测试。

```sh
cc -std=c11 -Wall -Wextra -Werror -Icore core/core_time.c tests/core_time_test.c -o core_time_test
./core_time_test
```
