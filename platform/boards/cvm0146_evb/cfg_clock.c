/**
 * @file    cfg_clock.c
 * @brief   板级时钟配置表（唯一真源，由 clock_tree.py 生成或手工维护）
 *
 * 外部晶振: 16 MHz, PLL: 120 MHz, clk_apb: 60 MHz
 * UART/SPI/I2C 源 = PLL_DIV2(60M); ADC 源 = PLL/4 = 30M(官方例程同值)
 *
 * 条目顺序无关：hal_clock_cfg_apply() 先应用 SCG 分频器条目（先建源），
 * 再应用外设条目。各条目合法源/分频规则见 doc/CVM014x_时钟HAL_量产方案.md：
 *   - SCG 分频器: 源=对应原始源, div ∈ {1,2,4,8,16,32,64}
 *   - 通信外设(UART/SPI/I2C): 源只能 *_DIV2 族, div 填 1
 *   - ADC: 源选原始源, div = 1 或偶数 2~16
 *   - 仅门控类(PORT/PDB/PWM/DMA/CMU...): 源填 NONE, div 填 1
 *
 * 量产功耗门禁：未使用的外设实例应置 enable=false 或删除条目。
 */

#include "cfg_clock.h"

const hal_clock_cfg_item_t hal_clock_cfg[] =
{
    /* ── SCG 分频器（外设时钟源，依赖根）──────────────────────
     * PLL_DIV2 只是节点名，实际分频由 div 决定：div=2 → 120M/2 = 60M
     * @note div=2=60M（UART2 波特率按此计算），不可改 div=1 */
    { HAL_CLOCK_PLL_DIV2, HAL_CLOCK_SRC_PLL, 2U, true },

    /* ── 通信外设（源 = PLL_DIV2 = 60 MHz，无分频）──────────────
     * @note 2026-09-15 恢复全表: boot 验证期曾裁剪 UART0/1、SPI、I2C、
     *       ADC、CMU、PDB、PWMLITE(为 CAN 排障消除变量)。九轮/十四轮
     *       悬案已破(s_rx_is_ext 越界 + cfg 栈垃圾), 裁剪与 CAN 故障
     *       无关 —— 且本表 boot/app 共用, 裁剪会饿死 app 的 ADC/CMU/
     *       PWM 外设时钟。 */
    { HAL_CLOCK_UART0, HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_UART1, HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_UART2, HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_UART3, HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_SPI0,  HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_SPI1,  HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_SPI2,  HAL_CLOCK_SRC_PLL_DIV2, 1U, true },
    { HAL_CLOCK_I2C,   HAL_CLOCK_SRC_PLL_DIV2, 1U, true },

    /* ── ADC（PLL 120MHz / 4 = 30 MHz，官方例程 adc_pdb_trigger 同值）
     *    注: ADC 12bit 采样率 2MSps 需 30MHz 时钟，60MHz 超规格 */
    { HAL_CLOCK_ADC0, HAL_CLOCK_SRC_PLL, 4U, true },
    { HAL_CLOCK_ADC1, HAL_CLOCK_SRC_PLL, 4U, true },

    /* LPIT 自由运行时基（hal_timer 使用）：源 PLL_DIV2 = 60 MHz。
     * 32 位计数回绕约 71.58 s，Core Time 的两次更新间隔必须远小于此值。 */
    { HAL_CLOCK_LPIT,  HAL_CLOCK_SRC_PLL_DIV2, 1U, true },

    /* ── 仅门控类 ────────────────────────────────────────────────
     * PORT 时钟不依赖复位默认值，显式开启（官方例程同做法） */
    { HAL_CLOCK_PORTA, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PORTB, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PORTC, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PORTD, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PORTE, HAL_CLOCK_SRC_NONE, 1U, true },

    /* CMU 时钟监测单元（hal_cmu 使用） */
    { HAL_CLOCK_CMU_PLL,  HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_CMU_FIRC, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_CMU_SOSC, HAL_CLOCK_SRC_NONE, 1U, true },

    /* PDB（工作时钟 = APB 60M，仅门控）
     * 注: ADC 已改为"软件触发 + 主循环轮询", 不再需要 PDB;
     *     这两项保留是给后续要用硬件触发(PDB/TRGMUX)时留的现成入口 */
    { HAL_CLOCK_PDB0, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PDB1, HAL_CLOCK_SRC_NONE, 1U, true },

    /* PWMLITE（PWM 输出，工作时钟 = APB 60M，仅门控；cfg_pwm.c 用到 0/1 两实例） */
    { HAL_CLOCK_PWMLITE0, HAL_CLOCK_SRC_NONE, 1U, true },
    { HAL_CLOCK_PWMLITE1, HAL_CLOCK_SRC_NONE, 1U, true },
};

const uint16_t hal_clock_cfg_num =
    (uint16_t)(sizeof(hal_clock_cfg) / sizeof(hal_clock_cfg[0]));