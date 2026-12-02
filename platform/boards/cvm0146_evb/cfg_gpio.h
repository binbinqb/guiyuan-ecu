/* CVM0146 EVB 引脚池声明。描述符定义在 cfg_gpio.c（EXPORT_GPIO），
 * 本文件只做 extern 声明。应用层句柄 = &gpio_LED_R。
 * 引脚分配见开发板快速入门表 1、表 3、表 8、表 9。 */

#ifndef CFG_GPIO_H
#define CFG_GPIO_H

#include "hal_gpio.h"

/* 单色 LED：0 点亮，1 熄灭。推挽输出，初始熄灭。 */
extern const hal_gpio_entry_t gpio_LED_R;   /* PTD1 */
extern const hal_gpio_entry_t gpio_LED_G;   /* PTD3 */
extern const hal_gpio_entry_t gpio_LED_B;   /* PTA17 */

/* 按键 S2~S4：0 按下，1 松开。内部上拉输入。 */
extern const hal_gpio_entry_t gpio_BTN1;    /* PTA12 */
extern const hal_gpio_entry_t gpio_BTN2;    /* PTA13 */
extern const hal_gpio_entry_t gpio_BTN3;    /* PTA14 */

/* 板载 USB 转 UART 接 UART2，PTD17=RX，PTE12=TX，复用 ALT3。 */
extern const hal_gpio_entry_t gpio_UART2_TX;
extern const hal_gpio_entry_t gpio_UART2_RX;

/* 板载 CAN 通信 1 对应 CAN0，PTE4=RX，PTE5=TX，复用 ALT5；
 * PTC1=STB，低为工作，高为待机。 */
extern const hal_gpio_entry_t gpio_CAN0_RX;
extern const hal_gpio_entry_t gpio_CAN0_TX;
extern const hal_gpio_entry_t gpio_CAN0_STB;

#endif /* CFG_GPIO_H */
