/**
 * @file    cfg_clock.h
 * @brief   时钟配置表声明（纯数据，零逻辑）
 *
 * 定义在 cfg_clock.c，本文件只做 extern 声明。
 * 外设时钟源/分频集中在此配置，hal_clock_cfg_apply() 遍历应用。
 */

#ifndef CFG_CLOCK_H
#define CFG_CLOCK_H

#include "hal_clock.h"

/* 外设时钟配置表（cfg_clock.c 定义） */
extern const hal_clock_cfg_item_t hal_clock_cfg[];
extern const uint16_t hal_clock_cfg_num;

#endif /* CFG_CLOCK_H */
