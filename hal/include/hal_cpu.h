#ifndef HAL_CPU_H
#define HAL_CPU_H

/* 运行后端（ports/）等待中断时使用的公共入口。实现在 platform 层，
 * 使 ports 不依赖具体 SoC 的私有头文件。 */
void cpu_wait_for_interrupt(void);

#endif
