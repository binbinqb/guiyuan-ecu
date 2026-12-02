/**
 * @file    hal_clock_cmd.c
 * @brief   时钟管理调试命令（Letter Shell）
 *
 * 提供 shell 命令：
 *   clock                        — 打印当前时钟频率表 + 最近一次错误
 *   clock cfg <名> <源> [分频]   — 运行时重配某外设/SCG 分频器时钟
 *
 * 注：系统时钟树（sys/core/apb 源切换）归 SystemInit() 所有，
 *     量产禁止运行时切换，故不提供 clock set 命令。
 *
 * 输出统一走 shellPrint()（letter-shell 内部 vsnprintf + write 通道）。
 * 严禁使用 C 库 printf —— 会把 stdio 文件层拖进链接，C 库初始化
 * 阶段 _sys_open 走半主机 BKPT，无调试器/未开 semihosting 时直接
 * 挂死在 main() 之前（2026-09-01 排查结论，详见工作日志）。
 *
 * 用法示例：
 *   clock
 *   clock cfg uart2 pll_div2 1
 *   clock cfg adc0 pll 2
 *   clock cfg portd none 1
 */

#include "hal_clock.h"
#include "hal_sh.h"
#include <stdlib.h>
#include <string.h>

/* ================================================================
 * 打印时钟频率表
 * ================================================================ */
static void clock_show(void)
{
    uint32_t f = 0U;
    const hal_clock_err_t *e = hal_clock_get_last_error();

    hal_sh_print( "\r\n[clock] 当前时钟频率:\r\n");

    if (hal_clock_get_freq(HAL_CLOCK_SYS, &f) == HAL_OK)  { hal_sh_print( "  clk_sys      : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_CORE, &f) == HAL_OK) { hal_sh_print( "  clk_core     : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_APB, &f) == HAL_OK)  { hal_sh_print( "  clk_apb      : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_FLS, &f) == HAL_OK)  { hal_sh_print( "  clk_fls      : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_PLL, &f) == HAL_OK)  { hal_sh_print( "  clk_pll      : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_PLL_DIV2, &f) == HAL_OK) { hal_sh_print( "  clk_pll_div2 : %lu Hz\r\n", (unsigned long)f); }
    if (hal_clock_get_freq(HAL_CLOCK_UART2, &f) == HAL_OK){ hal_sh_print( "  clk_uart2    : %lu Hz\r\n", (unsigned long)f); }

    /* 量产诊断：打印最近一次配置类失败 */
    if (e->stage != HAL_CLOCK_ERR_NONE) {
        hal_sh_print( "  [last-err] stage=%d name=%d item=%u\r\n",
                   (int)e->stage, (int)e->name, (unsigned)e->item);
    }
}

/* ================================================================
 * 解析字符串为时钟源
 * ================================================================ */
static hal_clock_source_t clock_parse_source(const char *s)
{
    if (s == NULL) { return HAL_CLOCK_SRC_NONE; }

    if (strcmp(s, "none")      == 0) { return HAL_CLOCK_SRC_NONE; }
    if (strcmp(s, "sosc")      == 0) { return HAL_CLOCK_SRC_SOSC; }
    if (strcmp(s, "firc")      == 0) { return HAL_CLOCK_SRC_FIRC; }
    if (strcmp(s, "sirc")      == 0) { return HAL_CLOCK_SRC_SIRC; }
    if (strcmp(s, "pll")       == 0) { return HAL_CLOCK_SRC_PLL; }
    if (strcmp(s, "sosc_div2") == 0) { return HAL_CLOCK_SRC_SOSC_DIV2; }
    if (strcmp(s, "pll_div2")  == 0) { return HAL_CLOCK_SRC_PLL_DIV2; }
    if (strcmp(s, "firc_div2") == 0) { return HAL_CLOCK_SRC_FIRC_DIV2; }
    if (strcmp(s, "sirc_div2") == 0) { return HAL_CLOCK_SRC_SIRC_DIV2; }

    return HAL_CLOCK_SRC_NONE;
}

/* ================================================================
 * 解析字符串为时钟名
 * ================================================================ */
static hal_clock_name_t clock_parse_name(const char *s)
{
    if (s == NULL) { return HAL_CLOCK_NUM; }

    if (strcmp(s, "uart0") == 0) { return HAL_CLOCK_UART0; }
    if (strcmp(s, "uart1") == 0) { return HAL_CLOCK_UART1; }
    if (strcmp(s, "uart2") == 0) { return HAL_CLOCK_UART2; }
    if (strcmp(s, "uart3") == 0) { return HAL_CLOCK_UART3; }
    if (strcmp(s, "spi0")  == 0) { return HAL_CLOCK_SPI0; }
    if (strcmp(s, "spi1")  == 0) { return HAL_CLOCK_SPI1; }
    if (strcmp(s, "spi2")  == 0) { return HAL_CLOCK_SPI2; }
    if (strcmp(s, "i2c")   == 0) { return HAL_CLOCK_I2C; }
    if (strcmp(s, "adc0")  == 0) { return HAL_CLOCK_ADC0; }
    if (strcmp(s, "adc1")  == 0) { return HAL_CLOCK_ADC1; }
    if (strcmp(s, "pll_div1") == 0) { return HAL_CLOCK_PLL_DIV1; }
    if (strcmp(s, "pll_div2") == 0) { return HAL_CLOCK_PLL_DIV2; }
    if (strcmp(s, "porta") == 0) { return HAL_CLOCK_PORTA; }
    if (strcmp(s, "portb") == 0) { return HAL_CLOCK_PORTB; }
    if (strcmp(s, "portc") == 0) { return HAL_CLOCK_PORTC; }
    if (strcmp(s, "portd") == 0) { return HAL_CLOCK_PORTD; }
    if (strcmp(s, "porte") == 0) { return HAL_CLOCK_PORTE; }
    if (strcmp(s, "dma")   == 0) { return HAL_CLOCK_DMA; }

    return HAL_CLOCK_NUM;
}

/* ================================================================
 * 配置外设时钟命令
 * ================================================================ */
static int clock_cfg_cmd(int argc, char *argv[])
{
    hal_clock_name_t name;
    hal_clock_source_t src;
    uint32_t div;
    const hal_clock_err_t *e;

    if (argc < 3) {
        hal_sh_print( "用法: clock cfg <名> <源> [分频]\r\n"
               "  名: uart0-3 spi0-2 i2c adc0/1 pll_div1/2 porta-e dma\r\n"
               "  源: none sosc firc sirc pll sosc_div2 pll_div2 firc_div2 sirc_div2\r\n"
               "  分频: 按能力规则, 缺省 1\r\n");
        return 0;
    }

    name = clock_parse_name(argv[1]);
    if (name == HAL_CLOCK_NUM) {
        hal_sh_print( "未知时钟名: %s\r\n", argv[1]);
        return 0;
    }

    src = clock_parse_source(argv[2]);
    div = (argc >= 4) ? (uint32_t)strtol(argv[3], (char **)0, 10) : 1U;

    if (hal_clock_configure(name, src, div, true) == HAL_OK) {
        hal_sh_print( "已配置 %s (源=%s, 分频=%lu)\r\n", argv[1], argv[2], (unsigned long)div);
    } else {
        e = hal_clock_get_last_error();
        hal_sh_print( "配置失败: stage=%d name=%d\r\n", (int)e->stage, (int)e->name);
    }
    clock_show();
    return 0;
}

/* ================================================================
 * 主命令分发
 * ================================================================ */
static int clock_cmd(int argc, char *argv[])
{
    if (argc >= 2 && strcmp(argv[1], "cfg") == 0) {
        return clock_cfg_cmd(argc - 1, &argv[1]);
    }
    clock_show();
    return 0;
}

/* 注册到 shell */
HAL_SH_EXPORT_CMD(clock, clock_cmd, "clock management: clock / clock cfg <name> <src> <div>");
