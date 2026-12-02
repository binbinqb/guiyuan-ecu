/**
 * @file    hal_sh_cfg.h
 * @brief   hal_sh 配置开关（历史深度 / 行缓冲 / 提示符 / 默认模式 / 超时）
 *
 * @details 本头集中所有可调参数, 改此处即改全局行为, 不碰实现文件。
 *          遵循"cfg 层纯表"精神：只有宏常量, 无逻辑。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_sh
 */

#ifndef HAL_SH_CFG_H
#define HAL_SH_CFG_H

#include "hal_sh.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup hal_sh_cfg Shell 配置
 * @brief hal_sh 可调参数集中处
 * @ingroup hal_sh
 * @{
 */

/* ── 历史 ─────────────────────────────────────────────────────── */
/** @brief 历史环形缓冲深度(最多回滚 N 条) */
#define HAL_SH_HISTORY_DEPTH        (8U)
/** @brief 单条历史最大长度(含 \0), 超出截断 */
#define HAL_SH_HISTORY_LINE_MAX     (64U)

/* ── 行编辑 ───────────────────────────────────────────────────── */
/** @brief 输入行缓冲最大长度(含 \0) */
#define HAL_SH_CMD_LINE_MAX         (128U)
/** @brief 单条命令最多参数个数(argv 数组容量, 含 argv[0]) */
#define HAL_SH_MAX_ARGS             (16U)
/** @brief ESC 序列容忍超时(ms): 超时未补齐则丢弃 ESC, 绝不卡死 */
#define HAL_SH_ESC_TIMEOUT_MS       (200U)

/* ── 提示符与模式 ─────────────────────────────────────────────── */
/** @brief 手动模式提示符(尾部含空格) */
#define HAL_SH_PROMPT               "CVM014x >> "
/** @brief 上电默认模式: 手动(有提示符+回显, 供人工 bring-up/调试); Alt+M 切 AUTO */
#define HAL_SH_DEFAULT_MODE         (HAL_SH_MODE_MANUAL)

/* ── 输出 ─────────────────────────────────────────────────────── */
/** @brief 版本字符串(ver 命令打印) */
#define HAL_SH_VERSION_STR          "1.0.0"
/** @brief hal_sh_print 内部格式化缓冲大小(字节) */
#define HAL_SH_PRINT_BUF            (256U)

/* ── 功能裁剪 ─────────────────────────────────────────────────── */
/** @brief 启用历史命令(上/下键回滚) */
#define HAL_SH_FEATURE_HISTORY      (1U)

/** @} */ /* end of defgroup hal_sh_cfg */

#ifdef __cplusplus
}
#endif

#endif /* HAL_SH_CFG_H */
