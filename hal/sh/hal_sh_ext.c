/**
 * @file    hal_sh_ext.c
 * @brief   hal_sh 外部集成层 — UART 绑定 / I/O / 轻量 printf / 内建命令 / 半主机桩
 *
 * @details 本文件把 hal_sh 接到具体平台(hal_uart)并提供:
 *          - UART 绑定: hal_sh_port_init() 绑定 hal_uart2 等实例;
 *          - 底层 I/O: hal_sh_putc/puts/getc(基于 hal_uart 阻塞写 + 非阻塞读);
 *          - 轻量 printf: hal_sh_print(), 自含 vsnprintf(支持 %[l][duxXcs%]
 *            与宽度 `%N` 右对齐 / `%-N` 左对齐, N<=99), 不依赖 C 库 stdio,
 *            规避半主机挂死;
 *          - 内建命令: help / ver / mode / history(经段注册, 与普通命令同待遇);
 *          - 半主机桩: 非 microlib 下提供 __use_no_semihosting + _sys_* 空桩,
 *            避免无调试器时 BKPT 挂死 main() 之前。
 *
 * 依赖: hal_sh.h(接口) / hal_sh_cfg.h(配置) / hal_uart.h(通道) / <string.h>。
 * 遵守 MISRA C:2012 Required 规则。
 *
 * @ingroup hal_sh
 */

#include "hal_sh.h"
#include "hal_sh_cfg.h"
#include "hal_uart.h"
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>

/* ── UART 绑定 ────────────────────────────────────────────────── */
static hal_uart_t *s_uart = NULL;   /**< 绑定的 UART 通道(由 hal_sh_port_init 设置) */

/* ── 轻量 printf 内部 ─────────────────────────────────────────── */

/**
 * @brief 受限写出单字符(受 size 限制, 超出仅计数)
 * @param pp  当前写指针(双指针)
 * @param pn  已写计数
 * @param size 缓冲容量
 * @param c   待写字符
 */
static void sh_outc(char **pp, size_t *pn, size_t size, char c)
{
    if (*pn < size) {
        **pp = c;
        (*pp)++;
    }
    (*pn)++;
}

/**
 * @brief 有符号长整数转十进制(写入 buf, 返回长度)
 * @param buf 输出缓冲
 * @param v   待转换值
 * @return 写入字符数
 */
static uint16_t sh_itoa10(char *buf, long v)
{
    uint16_t i = 0U;
    char     rev[12];
    int      ri = 0;

    if (v < 0L) {
        buf[i++] = '-';
        v = -v;
    }
    if (v == 0L) {
        buf[i++] = '0';
    }
    while (v > 0L) {
        rev[ri++] = (char)('0' + (v % 10L));
        v /= 10L;
    }
    while (ri > 0) {
        buf[i++] = rev[--ri];
    }
    return i;
}

/**
 * @brief 无符号长整数转十六进制(写入 buf, 返回长度)
 * @param buf  输出缓冲
 * @param v    待转换值
 * @param dig  数字表("0123456789abcdef" 或大写)
 * @return 写入字符数
 */
static uint16_t sh_utoa16(char *buf, unsigned long v, const char *dig)
{
    uint16_t i = 0U;
    char     rev[12];
    int      ri = 0;

    if (v == 0UL) {
        buf[i++] = '0';
    }
    while (v > 0UL) {
        rev[ri++] = dig[v & 0xFUL];
        v >>= 4;
    }
    while (ri > 0) {
        buf[i++] = rev[--ri];
    }
    return i;
}

/**
 * @brief 无符号长整数转十进制(写入 buf, 返回长度)
 * @param buf 输出缓冲
 * @param v   待转换值
 * @return 写入字符数
 */
static uint16_t sh_utoa10(char *buf, unsigned long v)
{
    uint16_t i = 0U;
    char     rev[12];
    int      ri = 0;

    /* 必须用十进制算法(%10 / /10), 不可复用 sh_utoa16:
     * sh_utoa16 是基 16 算法(v & 0xF, v >>= 4), 配 "0123456789" 表时
     * 一旦某 nibble > 9 就越界读(dig[10] 是结尾 '\0', dig[11~15] 越界),
     * 会往 buf 写入 '\0', 而 hal_sh_puts 按 strlen 发送 → 整行被截断。
     * rev[12] 足够: 32 位 unsigned long 最大 4294967295, 仅 10 位。 */
    if (v == 0UL) {
        buf[i++] = '0';
    }
    while (v > 0UL) {
        rev[ri++] = (char)('0' + (v % 10UL));
        v /= 10UL;
    }
    while (ri > 0) {
        buf[i++] = rev[--ri];
    }
    return i;
}

/**
 * @brief 自含 vsnprintf(仅支持子集, 不依赖 C 库 stdio)
 * @param dst  输出缓冲
 * @param size 缓冲容量(含结尾 \0 位置)
 * @param fmt  格式串
 * @param ap   可变参数列表
 * @return 本应写入的字符数(不含 \0), 截断时仍计入
 * @note  支持: %[l][duxXcs%] + 宽度 `%N`(右对齐) / `%-N`(左对齐), N<=99。
 */
static int sh_vsnprintf(char *dst, size_t size, const char *fmt, va_list ap)
{
    char   *p = dst;
    size_t  n = 0U;

    while (*fmt != '\0') {
        if (*fmt != '%') {
            sh_outc(&p, &n, size, *fmt);
            fmt++;
            continue;
        }
        fmt++;                              /* 跳过 % */
        if (*fmt == '%') {                 /* %% -> % */
            sh_outc(&p, &n, size, '%');
            fmt++;
            continue;
        }
        if (*fmt == '\0') {
            break;
        }

        int      left    = 0;              /* 左对齐标志 */
        if (*fmt == '-') {
            left = 1;
            fmt++;
        }
        int      width   = 0;              /* 宽度 */
        while ((*fmt >= '0') && (*fmt <= '9')) {
            width = (width * 10) + (*fmt - '0');
            fmt++;
        }
        int      is_long = 0;              /* l 修饰 */
        if (*fmt == 'l') {
            is_long = 1;
            fmt++;
        }
        char     conv = *fmt;
        if (conv == '\0') {
            break;
        }
        fmt++;

        const char *outp;
        int         outlen;
        char        field[16];
        uint16_t    fi = 0U;

        switch (conv) {
            case 'd':
            case 'i': {
                long v = is_long ? va_arg(ap, long) : (long)va_arg(ap, int);
                fi = sh_itoa10(field, v);
                outp = field; outlen = (int)fi;
                break;
            }
            case 'u': {
                unsigned long v = is_long ? va_arg(ap, unsigned long)
                                          : (unsigned long)va_arg(ap, unsigned int);
                fi = sh_utoa10(field, v);
                outp = field; outlen = (int)fi;
                break;
            }
            case 'x': {
                unsigned long v = is_long ? va_arg(ap, unsigned long)
                                          : (unsigned long)va_arg(ap, unsigned int);
                fi = sh_utoa16(field, v, "0123456789abcdef");
                outp = field; outlen = (int)fi;
                break;
            }
            case 'X': {
                unsigned long v = is_long ? va_arg(ap, unsigned long)
                                          : (unsigned long)va_arg(ap, unsigned int);
                fi = sh_utoa16(field, v, "0123456789ABCDEF");
                outp = field; outlen = (int)fi;
                break;
            }
            case 'c': {
                int ch = va_arg(ap, int);
                field[0] = (char)ch;
                outp = field; outlen = 1;
                break;
            }
            case 's': {
                const char *s = va_arg(ap, const char *);
                if (s == NULL) {
                    s = "(null)";
                }
                outp = s; outlen = (int)strlen(s);
                break;
            }
            default: {
                field[0] = conv;           /* 未知转换: 原样输出 */
                outp = field; outlen = 1;
                break;
            }
        }

        /* 跳过 '\0': 转换函数若异常写入 '\0', hal_sh_puts 按 strlen 发送会被截断,
         * 导致该行后续内容全部丢失(表现为"数据丢了一半")。
         * 在此过滤后, 最坏情况只丢一个字符, 不会毁掉整行输出。 */
        int pad = (outlen < width) ? (width - outlen) : 0;
        if (left) {
            for (int k = 0; k < outlen; k++) {
                if (outp[k] != '\0') { sh_outc(&p, &n, size, outp[k]); }
            }
            for (int k = 0; k < pad; k++)     { sh_outc(&p, &n, size, ' '); }
        } else {
            for (int k = 0; k < pad; k++)     { sh_outc(&p, &n, size, ' '); }
            for (int k = 0; k < outlen; k++) {
                if (outp[k] != '\0') { sh_outc(&p, &n, size, outp[k]); }
            }
        }
    }

    if (size > 0U) {
        if (n < size) {
            dst[n] = '\0';
        } else {
            dst[size - 1U] = '\0';
        }
    }
    return (int)n;
}

/* ── 底层 I/O（供 core / history / 命令调用）──────────────────── */

/**
 * @brief 绑定 UART 通道到 shell（只做绑定, 不初始化硬件）
 * @param uart UART 对象指针(如 &hal_uart2), 不得为 NULL
 * @retval HAL_OK 成功；@ref HAL_ERR_PARAM(uart 为 NULL)
 * @note  调用前需由平台层先 `hal_uart_init()` 完成硬件初始化。
 */
hal_status_t hal_sh_port_init(hal_uart_t *uart)
{
    if (uart == NULL) {
        return HAL_ERR_PARAM;
    }
    s_uart = uart;
    return HAL_OK;
}

/**
 * @brief 向绑定 UART 阻塞写一字符串（不含结尾 \0）
 * @param s 以 \0 结尾的字符串
 */
void hal_sh_puts(const char *s)
{
    if ((s_uart != NULL) && (s != NULL)) {
        (void)hal_uart_write(s_uart, (const uint8_t *)s, (uint32_t)strlen(s), NULL);
    }
}

/**
 * @brief 向绑定 UART 阻塞写一个字符
 * @param c 待发送字符
 */
void hal_sh_putc(char c)
{
    if (s_uart != NULL) {
        (void)hal_uart_write(s_uart, (const uint8_t *)&c, 1U, NULL);
    }
}

/**
 * @brief 从绑定 UART 非阻塞读一个字节
 * @return 读到字节(0~255)；无数据返回 -1
 */
int hal_sh_getc(void)
{
    uint8_t  c   = 0U;
    uint32_t got = 0U;

    if (s_uart == NULL) {
        return -1;
    }
    if ((hal_uart_read(s_uart, &c, 1U, &got) == HAL_OK) && (got > 0U)) {
        return (int)c;
    }
    return -1;
}

/**
 * @brief 格式化打印（替代 letter-shell 的 shellPrint）
 * @param fmt 格式串, 支持 %[l][duxXcs%] 与宽度 `%N`(右对齐) / `%-N`(左对齐), N<=99
 * @param ... 可变参数
 * @retval 已格式化字符数(不含结尾 \0)
 * @note  内部自含轻量格式化器, 不依赖 C 库 stdio, 规避半主机挂死。
 */
int hal_sh_print(const char *fmt, ...)
{
    static char buf[HAL_SH_PRINT_BUF];   /* 裸机单线程, 静态缓冲安全 */
    va_list    ap;
    int        n;

    va_start(ap, fmt);
    n = sh_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    hal_sh_puts(buf);
    return n;
}

/**
 * @brief 上电横幅 + 初始提示符（进主循环前调用一次）
 * @details 打印 shell 版本与模式提示; MANUAL 模式追加提示符, 让人眼确认
 *          shell 已就绪且可交互(旧 letter-shell 有提示符, 新 shell 默认 AUTO
 *          不回显不提示, 上电静默易被误判为"不能用")。
 * @note  仅用阻塞写, 不依赖 hal_systick 时基; hal_sh_port_init 之后调用。
 */
void hal_sh_banner(void)
{
    hal_sh_print("\r\nhal_sh %s ready", HAL_SH_VERSION_STR);
    if (hal_sh_get_mode() == HAL_SH_MODE_MANUAL) {
        hal_sh_print("  (MANUAL, Alt+M -> AUTO)\r\n" HAL_SH_PROMPT);
    } else {
        hal_sh_print("  (AUTO, Alt+M -> MANUAL)\r\n");
    }
}

/**
 * @brief 严格解析十进制无符号整数
 * @param[in]  s   待解析字符串(以 \0 结尾)
 * @param[out] val 解析结果; **仅当返回 true 时有效**(失败时不写)
 * @retval true  成功(非空且整串均为 '0'~'9', 未溢出)
 * @retval false 失败(空串 / NULL / 含非数字字符 / 溢出 uint32)
 * @details 严格要求"整串都是数字": `"12a"` / `"-1"` / `" 12"` 一律判失败。
 *          调用方据此给出明确提示, 不要把解析失败静默当成 0。
 * @note  不用 strtoul —— 它溢出时走 __rt_raise → _sys_exit(半主机桩),
 *        与 __use_no_semihosting 冲突会挂死 shell(踩坑记录)。
 * @warning 本函数是 **shell 参数解析的唯一真源**。曾因各命令文件各写一份,
 *          且有的实现把非数字字符当 0 返回, 导致 `adc read abc` 静默读第 0 路
 *          (现象为"命令没报错但结果不对")。新增命令请一律调本函数。
 */
bool hal_sh_parse_u32(const char *s, uint32_t *val)
{
    uint32_t v = 0U;

    if ((s == NULL) || (val == NULL) || (*s == '\0')) {
        return false;
    }

    while (*s != '\0') {
        uint32_t d;

        if ((*s < '0') || (*s > '9')) {
            return false;                       /* 出现非数字字符: 整串判失败 */
        }
        d = (uint32_t)(*s - '0');

        if (v > ((0xFFFFFFFFUL - d) / 10U)) {
            return false;                       /* 再乘 10 加 d 会溢出 */
        }
        v = (v * 10U) + d;
        s++;
    }

    *val = v;
    return true;
}

/* ── 内建命令（经段注册, 与普通命令同待遇）────────────────────── */

/**
 * @brief 内建: 列出全部命令
 */
static int sh_cmd_help(int argc, char *argv[])
{
    HAL_UNUSED(argc);
    HAL_UNUSED(argv);
    hal_sh_print("Commands:\r\n");
    hal_sh_cmd_list_print();
    return HAL_OK;
}
HAL_SH_EXPORT_CMD(help, sh_cmd_help, "list all commands");

/**
 * @brief 内建: 显示 shell 版本
 */
static int sh_cmd_ver(int argc, char *argv[])
{
    HAL_UNUSED(argc);
    HAL_UNUSED(argv);
    hal_sh_print("hal_sh %s\r\n", HAL_SH_VERSION_STR);
    return HAL_OK;
}
HAL_SH_EXPORT_CMD(ver, sh_cmd_ver, "show shell version");

/**
 * @brief 内建: 显示/切换运行模式
 * @details 无参打印当前模式; `mode auto`/`mode manual` 切换。
 */
static int sh_cmd_mode(int argc, char *argv[])
{
    if (argc >= 2) {
        if (strcmp(argv[1], "auto") == 0) {
            (void)hal_sh_set_mode(HAL_SH_MODE_AUTO);
        } else if (strcmp(argv[1], "manual") == 0) {
            (void)hal_sh_set_mode(HAL_SH_MODE_MANUAL);
        } else {
            hal_sh_print("usage: mode [auto|manual]\r\n");
            return HAL_SH_ERR_PARAM;
        }
    }
    hal_sh_print("mode: %s\r\n",
                 (hal_sh_get_mode() == HAL_SH_MODE_AUTO) ? "auto" : "manual");
    return HAL_OK;
}
HAL_SH_EXPORT_CMD(mode, sh_cmd_mode, "show/set mode: mode [auto|manual]");

/**
 * @brief 内建: 打印历史命令（最新在上）
 */
static int sh_cmd_history(int argc, char *argv[])
{
    const char *h;
    HAL_UNUSED(argc);
    HAL_UNUSED(argv);

    hal_sh_history_reset_cursor();
    while ((h = hal_sh_history_prev()) != NULL) {
        hal_sh_print("%s\r\n", h);
    }
    return HAL_OK;
}
HAL_SH_EXPORT_CMD(history, sh_cmd_history, "show command history");
