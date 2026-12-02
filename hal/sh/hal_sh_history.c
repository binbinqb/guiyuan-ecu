/**
 * @file    hal_sh_history.c
 * @brief   hal_sh 静态环形历史缓冲（8×64B）
 *
 * @details 历史存储为固定大小静态数组, 不依赖堆, 上/下方向键回滚,
 *          超出深度后覆盖最旧一条。游标模型:
 *          - `s_cur = -1` 表示"最新之后"(即当前空行, 等待新输入);
 *          - `s_cur = 0`   表示最新一条;
 *          - `s_cur` 增大表示更早的历史。
 *
 * 依赖: hal_sh.h(接口) / hal_sh_cfg.h(深度与行宽) / <string.h>。
 * 遵守 MISRA C:2012 Required 规则。
 *
 * @ingroup hal_sh
 */

#include "hal_sh.h"
#include "hal_sh_cfg.h"
#include <string.h>

/* ── 静态存储 ─────────────────────────────────────────────────── */
static char     s_hist[HAL_SH_HISTORY_DEPTH][HAL_SH_HISTORY_LINE_MAX]; /**< 历史槽 */
static uint8_t  s_head = 0U;   /**< 下一个写入位置(环形) */
static uint8_t  s_count = 0U;  /**< 已存条数(<= DEPTH) */
static int8_t   s_cur  = -1;   /**< 历史游标(-1=最新之后) */

/* ── 内部: 游标/头指针换算为槽下标 ────────────────────────────── */
/**
 * @brief 由游标值换算历史槽下标
 * @param cur 游标(0=最新, 越大越早)
 * @return 槽下标
 */
static uint8_t hist_index(int8_t cur)
{
    return (uint8_t)((s_head + HAL_SH_HISTORY_DEPTH - 1U - (uint8_t)cur)
                     % HAL_SH_HISTORY_DEPTH);
}

/* ── 对外 API ─────────────────────────────────────────────────── */

/**
 * @brief 追加一条命令到历史环形缓冲
 * @param cmd 命令字符串(以 \0 结尾)
 * @note  空串或与最新一条重复时跳过(避免连续重复);
 *        返回后游标复位到"最新之后"。
 */
void hal_sh_history_add(const char *cmd)
{
    size_t n;

    if ((cmd == NULL) || (cmd[0] == '\0')) {
        return;
    }

    /* 跳过与最新一条完全相同的命令 */
    if (s_count > 0U) {
        uint8_t last = (s_head == 0U) ? (HAL_SH_HISTORY_DEPTH - 1U)
                                      : (uint8_t)(s_head - 1U);
        if (strcmp(s_hist[last], cmd) == 0) {
            s_cur = -1;
            return;
        }
    }

    n = strlen(cmd);
    if (n > (size_t)(HAL_SH_HISTORY_LINE_MAX - 1U)) {
        n = (size_t)(HAL_SH_HISTORY_LINE_MAX - 1U);
    }
    (void)memcpy(s_hist[s_head], cmd, n);
    s_hist[s_head][n] = '\0';

    s_head = (uint8_t)((s_head + 1U) % HAL_SH_HISTORY_DEPTH);
    if (s_count < HAL_SH_HISTORY_DEPTH) {
        s_count++;
    }
    s_cur = -1;
}

/**
 * @brief 回退到更早一条历史（上方向键）
 * @return 历史字符串指针(调用方需立即使用, 不可长期持有);
 *         已是最旧历史时返回 NULL。
 */
const char *hal_sh_history_prev(void)
{
    if ((s_count == 0U) || (s_cur >= (int8_t)(s_count - 1))) {
        return NULL;
    }
    s_cur++;
    return s_hist[hist_index(s_cur)];
}

/**
 * @brief 前进到更新一条历史（下方向键）
 * @return 历史字符串指针; 已回到"最新之后"(空行)时返回 NULL。
 */
const char *hal_sh_history_next(void)
{
    if (s_cur < 0) {
        return NULL;   /* 已是最新之后 */
    }
    if (s_cur == 0) {
        s_cur = -1;
        return NULL;   /* 回空行 */
    }
    s_cur--;
    return s_hist[hist_index(s_cur)];
}

/**
 * @brief 新行开始时将历史游标复位到"最新之后"
 */
void hal_sh_history_reset_cursor(void)
{
    s_cur = -1;
}
