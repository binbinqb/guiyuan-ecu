/**
 * @file    hal_sh_core.c
 * @brief   hal_sh 命令引擎 + 行编辑状态机（非阻塞）
 *
 * @details 本文件实现 shell 的"大脑":
 *          - 命令查找: 遍历 `hal_sh_cmd` 段(armlink 自动生成边界符号)；
 *          - 引号感知分词: 支持 "a b" 含空格参数；
 *          - 执行: 调用命令函数, 强制追加 `+RET:<n>` 哨兵行；
 *          - 行编辑状态机: ESC / Alt+M / 退格 / Tab 全部非阻塞,
 *            依赖 hal_uart_read 非阻塞读 + hal_systick_ms 超时,
 *            彻底规避"收到 ESC 后无条件阻塞读两次导致主循环卡死"。
 *
 * 依赖: hal_sh.h(接口) / hal_sh_cfg.h(配置) / hal_systick.h(时基) /
 *       hal_sh_history(环形历史) / hal_sh_ext(底层 I/O 与打印)。
 *
 * 遵守 MISRA C:2012 Required 规则。
 *
 * @ingroup hal_sh
 */

#include "hal_sh.h"
#include "hal_sh_cfg.h"
#include "hal_systick.h"
#include <string.h>

/* ── 静态状态 ─────────────────────────────────────────────────── */
static hal_sh_mode_t  s_mode      = HAL_SH_DEFAULT_MODE;  /**< 当前运行模式 */
static char           s_line[HAL_SH_CMD_LINE_MAX];        /**< 输入行缓冲 */
static uint16_t       s_line_len  = 0U;                   /**< 当前行长度 */
static uint8_t        s_esc       = 0U;                   /**< ESC 状态机: 0普通/1收ESC/2收ESC[ */
static uint32_t       s_esc_t0    = 0U;                   /**< ESC 时间戳(ms) */

/* ── 段遍历辅助 ───────────────────────────────────────────────── */
/** @brief 遍历 hal_sh_cmd 段内所有命令描述符 */
#define HAL_SH_FOR_EACH(_p) \
    for ((_p) = HAL_SH_CMD_START; (_p) < HAL_SH_CMD_STOP; ++(_p))

/**
 * @brief 计算字符串长度(限长, 规避 strnlen 依赖)
 * @param s   源字符串
 * @param max 最大长度(含结尾 \0 位置)
 * @return 实际字符数(不含 \0), 不超过 max
 */
static uint16_t sh_strnlen(const char *s, uint16_t max)
{
    uint16_t n = 0U;
    if (s != NULL) {
        while ((s[n] != '\0') && (n < max)) {
            n++;
        }
    }
    return n;
}

/**
 * @brief 引号感知分词
 * @param line  以 \0 结尾的输入行(原地改写为 \0 分隔的 argv)
 * @param argc  [out] 参数个数
 * @param argv  [out] 参数数组(容量 HAL_SH_MAX_ARGS)
 * @details 空白分隔; 双引号/单引号内的空白保留, 引号本身被剥离。
 */
static void hal_sh_tokenize(char *line, int *argc, char **argv)
{
    int       ac = 0;
    char     *p  = line;

    while ((*p != '\0') && (ac < (int)HAL_SH_MAX_ARGS)) {
        /* 跳过前导空白 */
        while ((*p == ' ') || (*p == '\t')) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        char quote = '\0';
        if ((*p == '"') || (*p == '\'')) {
            quote = *p;
            p++;
        }

        argv[ac++] = p;

        /* 读到一个参数, 直到分隔符或配对引号 */
        while (*p != '\0') {
            if (quote != '\0') {
                if (*p == quote) {
                    *p = '\0';
                    p++;
                    break;
                }
            } else {
                if ((*p == ' ') || (*p == '\t')) {
                    *p = '\0';
                    p++;
                    break;
                }
            }
            p++;
        }
    }

    *argc = ac;
}

/**
 * @brief 打印全部已注册命令(名称 + 描述)
 * @details 遍历 `hal_sh_cmd` 段; 供内建 help 命令与 Tab 键复用。
 */
void hal_sh_cmd_list_print(void)
{
    const hal_sh_cmd_t *p;
    HAL_SH_FOR_EACH(p) {
        if (p->name == NULL) {
            continue;
        }
        hal_sh_print("  %-10s %s\r\n", p->name,
                     (p->desc != NULL) ? p->desc : "");
    }
}

/**
 * @brief 在段内按名查找并执行命令
 * @param argc 参数个数
 * @param argv 参数数组(argv[0]=命令名)
 * @return 命令返回值; 未找到返回 @ref HAL_SH_ERR_NOTFOUND
 */
static int hal_sh_exec(int argc, char *argv[])
{
    const char *name = argv[0];
    const hal_sh_cmd_t *p;

    HAL_SH_FOR_EACH(p) {
        if ((p->func == NULL) || (p->name == NULL)) {
            continue;
        }
        if (strcmp(p->name, name) == 0) {
            return p->func(argc, argv);
        }
    }

    hal_sh_print("%s: command not found\r\n", name);
    return HAL_SH_ERR_NOTFOUND;
}

/**
 * @brief 执行当前输入行(分词 + 执行 + 追加 +RET 哨兵)
 */
static void hal_sh_execute_line(void)
{
    s_line[s_line_len] = '\0';

    if (s_line_len > 0U) {
#if HAL_SH_FEATURE_HISTORY
        hal_sh_history_add(s_line);
#endif
        int      argc = 0;
        char    *argv[HAL_SH_MAX_ARGS];
        (void)hal_sh_tokenize(s_line, &argc, argv);

        int rc = (argc > 0) ? hal_sh_exec(argc, argv) : HAL_SH_OK;
        hal_sh_print("\r\n+RET:%d\r\n", rc);
    }

    s_line_len = 0U;
    hal_sh_history_reset_cursor();
    if (s_mode == HAL_SH_MODE_MANUAL) {
        hal_sh_print(HAL_SH_PROMPT);
    }
}

/**
 * @brief 重绘 MANUAL 模式当前行(清旧行 + 提示符 + 新内容)
 * @note  仅 MANUAL 模式有效; 用于历史回滚时刷新显示。
 */
static void hal_sh_redraw_line(void)
{
    if (s_mode != HAL_SH_MODE_MANUAL) {
        return;
    }
    uint16_t plen = (uint16_t)(sizeof(HAL_SH_PROMPT) - 1U);
    hal_sh_print("\r");
    for (uint16_t i = 0U; i < (s_line_len + plen); i++) {
        hal_sh_putc(' ');
    }
    hal_sh_print("\r" HAL_SH_PROMPT "%s", s_line);
}

/**
 * @brief 把历史字符串回填到当前行缓冲并重绘
 * @param h 历史字符串(以 \0 结尾)
 */
static void hal_sh_apply_history(const char *h)
{
    if (h == NULL) {
        return;
    }
    s_line_len = sh_strnlen(h, (uint16_t)(HAL_SH_CMD_LINE_MAX - 1U));
    (void)memcpy(s_line, h, (size_t)s_line_len);
    hal_sh_redraw_line();
}

/**
 * @brief 单字符行编辑处理（非阻塞状态机核心）
 * @param c 已接收的字符
 */
static void hal_sh_on_char(uint8_t c)
{
    /* ── ESC 续接态 ── */
    if (s_esc == 1U) {
        if ((c == 'm') || (c == 'M')) {
            /* Alt+M: 切换 AUTO <-> MANUAL, 并立即刷新提示符 */
            (void)hal_sh_set_mode((s_mode == HAL_SH_MODE_AUTO)
                                  ? HAL_SH_MODE_MANUAL : HAL_SH_MODE_AUTO);
            if (s_mode == HAL_SH_MODE_MANUAL) {
                hal_sh_print("\r\n" HAL_SH_PROMPT);
            } else {
                hal_sh_print("\r\n");
            }
        } else if (c == '[') {
            /* 方向键前缀 ESC[ */
            s_esc = 2U;
            s_esc_t0 = hal_systick_ms();
        } else {
            s_esc = 0U;   /* 其他 ESC 序列: 丢弃, 不阻塞 */
        }
        return;
    }
    if (s_esc == 2U) {
        if (c == 'A') {                       /* 上方向键: 历史 prev */
#if HAL_SH_FEATURE_HISTORY
            hal_sh_apply_history(hal_sh_history_prev());
#endif
        } else if (c == 'B') {                /* 下方向键: 历史 next */
#if HAL_SH_FEATURE_HISTORY
            const char *h = hal_sh_history_next();
            if (h != NULL) {
                hal_sh_apply_history(h);
            } else {
                s_line_len = 0U;
                hal_sh_redraw_line();
            }
#endif
        }
        s_esc = 0U;
        return;
    }

    /* ── 普通态 ── */
    switch (c) {
        case 0x1BU:                            /* ESC: 进 ESC 态, 记时戳 */
            s_esc = 1U;
            s_esc_t0 = hal_systick_ms();
            break;

        case '\r':
        case '\n':                            /* 行结束 */
            if (s_mode == HAL_SH_MODE_MANUAL) {
                hal_sh_print("\r\n");
            }
            hal_sh_execute_line();
            break;

        case 0x08U:
        case 0x7FU:                           /* 退格 / DEL */
            if (s_line_len > 0U) {
                s_line_len--;
                if (s_mode == HAL_SH_MODE_MANUAL) {
                    hal_sh_putc('\b');
                    hal_sh_putc(' ');
                    hal_sh_putc('\b');
                }
            }
            break;

        case '\t':                            /* Tab: 仅 MANUAL 触发 help */
            if (s_mode == HAL_SH_MODE_MANUAL) {
                hal_sh_cmd_list_print();
            }
            break;

        default:                              /* 可见字符 */
            if ((c >= 0x20U) && (s_line_len < (HAL_SH_CMD_LINE_MAX - 1U))) {
                s_line[s_line_len++] = (char)c;
                if (s_mode == HAL_SH_MODE_MANUAL) {
                    hal_sh_putc((char)c);
                }
            }
            break;
    }
}

/* ── 对外 API ─────────────────────────────────────────────────── */

/**
 * @brief 读取当前运行模式
 * @return 当前 @ref hal_sh_mode_t
 */
hal_sh_mode_t hal_sh_get_mode(void)
{
    return s_mode;
}

/**
 * @brief 设置运行模式（core 与内建 mode 命令共用）
 * @param mode 目标模式 @ref hal_sh_mode_t
 * @retval HAL_OK 成功
 * @note  本函数只改状态, 不打印提示符; 提示符刷新由调用方
 *        (Alt+M 切换 / 行结束) 统一负责, 避免重复输出。
 */
hal_status_t hal_sh_set_mode(hal_sh_mode_t mode)
{
    if (mode != s_mode) {
        s_mode = mode;
        s_line_len = 0U;
        hal_sh_history_reset_cursor();
    }
    return HAL_OK;
}

/**
 * @brief 主循环任务（每周期调用一次）
 * @details 非阻塞读取 UART 字节喂入行编辑状态机; 内部处理 ESC 超时,
 *          绝不因等待 ESC 后续字节而阻塞主循环。
 */
void hal_sh_task(void)
{
    int c;

    /* ESC 序列超时丢弃: 避免卡死 */
    if (s_esc != 0U) {
        if (hal_systick_elapsed(s_esc_t0, HAL_SH_ESC_TIMEOUT_MS)) {
            s_esc = 0U;
        }
    }

    while ((c = hal_sh_getc()) >= 0) {
        hal_sh_on_char((uint8_t)c);
    }
}
