/**
 * @file    hal_sh.h
 * @brief   hal_sh 自研 Shell 解释器 — 平台无关接口（唯一对外头）
 *
 * @details 本头是 hal_sh 中间件唯一对外接口，替换 letter-shell。设计目标：
 *          - 段注册：命令用 @ref HAL_SH_EXPORT_CMD 落入 `hal_sh_cmd` 段，
 *            core 通过 armlink 自动生成的 `hal_sh_cmd$$Base/Limit` 边界符号遍历，
 *            无需改动 scatter 链接脚本（工程既有 `gpio_pins` 段同机制）。
 *          - 双模式：@ref HAL_SH_MODE_AUTO（默认，无前缀，供 Python 脚本喂命令）
 *            与 @ref HAL_SH_MODE_MANUAL（提示符 `CVM014x >> `，人工交互），
 *            终端按 `Alt+M`（`ESC m`）切换。
 *          - 返回码协议：命令只管自由输出，core 执行后强制追加一行
 *            `+RET:<n>` 哨兵（n 即命令返回值，遵循 @ref hal_status_t 语义，
 *            0=成功，负值=错误），自动化模式 Python 正则可稳抓。
 *          - 行编辑状态机：ESC / Alt+M / 退格 / Tab 全部非阻塞，
 *            依赖 @ref hal_uart_read 非阻塞读 + @ref hal_systick_ms 超时，
 *            彻底规避参考实现"收到 ESC 后无条件阻塞读两次导致主循环卡死"。
 *
 * @section HAL_SH_FILES 文件清单
 * | 文件 | 职责 |
 * |---|---|
 * | `hal_sh.h`                  | 本头文件, 唯一对外接口 |
 * | `hal_sh_cfg.h`              | 配置开关(历史深度/行缓冲/提示符/默认模式/超时) |
 * | `hal_sh_core.c`             | 命令引擎 + 行编辑状态机 + hal_sh_task |
 * | `hal_sh_history.c`          | 静态环形历史(8×64B) |
 * | `hal_sh_ext.c`              | UART 绑定 + I/O + 轻量 printf + 内建命令 + 半主机桩 |
 *
 * @section HAL_SH_USAGE 使用流程
 * @code
 *   hal_uart_init(&hal_uart2, &uart2_cfg);   // 先初始化 UART(平台层负责)
 *   hal_sh_port_init(&hal_uart2);            // 绑定 UART 到 shell
 *   for (;;) {
 *       hal_sh_task();                       // 主循环周期调用
 *   }
 * @endcode
 *
 * @note    本头零 SDK 依赖；命令文件只需 `#include "hal_sh.h"`。
 * @warning 段边界符号 `hal_sh_cmd$$Base/Limit` 由链接器按段名自动生成，
 *          不可手工定义；改段名需同步改 @ref HAL_SH_CMD_SECTION。
 *
 * @author  CVM014x BCM 项目
 * @version 1.0.0
 *
 * @ingroup hal_sh
 */

#ifndef HAL_SH_H
#define HAL_SH_H

#include "hal_comm.h"
#include "hal_uart.h"
#include <stddef.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup hal_sh Shell 中间件
 * @brief 自研命令行解释器, 适配 hal_uart, 服务自动化测试与人工调试
 * @ingroup hal_comm
 * @{
 */

/* ── 命令函数签名 ─────────────────────────────────────────────── */
/**
 * @brief 命令函数签名
 * @param argc 参数个数(argv[0] 为命令名自身)
 * @param argv 参数数组, argv[0]=命令名, argv[1..argc-1]=实参
 * @retval 命令返回码, 遵循 @ref hal_status_t 语义: 0=成功, 负值=错误
 */
typedef int (*hal_sh_cmd_func_t)(int argc, char *argv[]);

/* ── 命令描述符（落入 `hal_sh_cmd` 段, 由 core 遍历）──────────── */
/**
 * @brief 命令描述符
 */
typedef struct {
    const char          *name;   /**< 命令名(段注册宏自动取 #_name) */
    hal_sh_cmd_func_t   func;    /**< 命令函数 */
    const char          *desc;   /**< 帮助文本(help 命令打印) */
} hal_sh_cmd_t;

/* ── 命令描述符段名（armlink/IAR/GCC 依此生成边界符号） ──────────── */
/** @brief 命令段名, 链接器据此生成 `hal_sh_cmd$$Base` / `hal_sh_cmd$$Limit` */
#define HAL_SH_CMD_SECTION      "hal_sh_cmd"

/* ── 段边界符号（按编译器分支声明, 链接器自动生成, 禁止手工定义） ── */
#if defined(__CC_ARM) || (defined(__ARMCC_VERSION) && __ARMCC_VERSION >= 6000000)
    extern const hal_sh_cmd_t hal_sh_cmd$$Base;    /**< 段首符号(armlink 生成) */
    extern const hal_sh_cmd_t hal_sh_cmd$$Limit;   /**< 段尾符号(armlink 生成) */
    #define HAL_SH_CMD_START    ((const hal_sh_cmd_t *)&hal_sh_cmd$$Base)
    #define HAL_SH_CMD_STOP     ((const hal_sh_cmd_t *)&hal_sh_cmd$$Limit)
#elif defined(__ICCARM__)
    #pragma section="hal_sh_cmd"
    #define HAL_SH_CMD_START    ((const hal_sh_cmd_t *)__section_begin("hal_sh_cmd"))
    #define HAL_SH_CMD_STOP     ((const hal_sh_cmd_t *)__section_end("hal_sh_cmd"))
#elif defined(__GNUC__)
    extern const hal_sh_cmd_t __start_hal_sh_cmd;  /**< 段首符号(GCC 生成) */
    extern const hal_sh_cmd_t __stop_hal_sh_cmd;   /**< 段尾符号(GCC 生成) */
    #define HAL_SH_CMD_START    (&__start_hal_sh_cmd)
    #define HAL_SH_CMD_STOP     (&__stop_hal_sh_cmd)
#else
    #error "hal_sh: unsupported compiler (need ARMCC / IAR / GCC)"
#endif

/**
 * @brief 导出一条命令到 `hal_sh_cmd` 段
 * @param _name 命令名(标识符, 宏内自动字符串化)
 * @param _func 命令函数(签名 @ref hal_sh_cmd_func_t)
 * @param _desc 帮助文本(字符串字面量)
 * @note  此宏生成 `static const` 段对象, 无需在别处引用即被链接器保留。
 *        用法: `HAL_SH_EXPORT_CMD(gpio, shell_gpio, "gpio -- list | name [0|1|t]");`
 */
#define HAL_SH_EXPORT_CMD(_name, _func, _desc)                                 \
    static const hal_sh_cmd_t _func##_shcmd                                  \
        __attribute__((used, section(HAL_SH_CMD_SECTION))) = {               \
        .name = #_name, .func = (_func), .desc = (_desc) }

/**
 * @brief 运行模式
 */
typedef enum {
    HAL_SH_MODE_AUTO    = 0,    /**< 自动化模式(默认, 无提示符, 供 Python 喂命令) */
    HAL_SH_MODE_MANUAL,         /**< 手动模式(提示符 `CVM014x >> `, 人工交互) */
} hal_sh_mode_t;

/**
 * @brief shell 层返回码（命令返回值遵循 @ref hal_status_t 语义）
 * @note  这些值仅用于 core 内部表达"命令未找到/参数错"等 shell 级状态,
 *        命令函数自身应直接返回 @ref hal_status_t（HAL_OK / 负值）。
 */
#define HAL_SH_OK            (0)     /**< 成功 */
#define HAL_SH_ERR           (-1)    /**< 通用错误 */
#define HAL_SH_ERR_NOTFOUND  (-2)    /**< 命令未找到 */
#define HAL_SH_ERR_PARAM     (-3)    /**< 参数错误 */

/* ── 对外 API ──────────────────────────────────────────────────── */

/**
 * @brief 绑定 UART 通道到 shell（只做绑定, 不初始化硬件）
 * @param uart UART 对象指针(如 &hal_uart2), 不得为 NULL
 * @retval HAL_OK 成功；@ref HAL_ERR_PARAM(uart 为 NULL)
 * @note  调用前需由平台层先 `hal_uart_init()` 完成硬件初始化。
 */
hal_status_t hal_sh_port_init(hal_uart_t *uart);

/**
 * @brief 主循环任务（每周期调用一次）
 * @details 非阻塞读取 UART 字节喂入行编辑状态机; 收到完整行后分词执行,
 *          并强制追加 `+RET:<n>` 哨兵行。内部处理 ESC / Alt+M / 退格 / Tab。
 * @note  依赖 @ref hal_systick_ms 时基(启动链中须早于本函数调用)。
 */
void hal_sh_task(void);

/**
 * @brief 格式化打印（替代 letter-shell 的 shellPrint）
 * @param fmt 格式串, 支持 %[l][duxXcs%] 与 `%-N` 左对齐宽度(N<=99)
 * @param ... 可变参数
 * @retval 已格式化字符数(不含结尾 \0)
 * @note  内部不依赖 C 库 stdio, 自含轻量格式化器, 规避半主机挂死。
 */
int hal_sh_print(const char *fmt, ...);

/**
 * @brief 读取当前运行模式
 * @return 当前 @ref hal_sh_mode_t
 */
hal_sh_mode_t hal_sh_get_mode(void);

/**
 * @brief 设置运行模式（core 与内建 mode 命令共用）
 * @param mode 目标模式 @ref hal_sh_mode_t
 * @retval HAL_OK 成功
 * @note  本函数只改状态, 不打印提示符; 提示符刷新由调用方
 *        (Alt+M 切换 / 行结束) 统一负责, 避免重复输出。
 */
hal_status_t hal_sh_set_mode(hal_sh_mode_t mode);

/**
 * @brief 上电横幅 + 初始提示符（进主循环前调用一次）
 * @details 打印 shell 版本与当前模式提示, MANUAL 模式额外打印提示符,
 *          让人眼确认 shell 已就绪并可交互。AUTO 模式仅打印版本行。
 * @note  须在 @ref hal_sh_port_init 之后、主循环之前调用;
 *        内部仅用阻塞写, 不依赖 @ref hal_systick 时基。
 */
void hal_sh_banner(void);

/**
 * @brief 严格解析十进制无符号整数（shell 命令参数解析的唯一真源）
 * @param[in]  s   待解析字符串(以 \0 结尾)
 * @param[out] val 解析结果; **仅当返回 true 时有效**
 * @retval true  成功(非空且整串均为 '0'~'9', 未溢出 uint32)
 * @retval false 失败(空串 / NULL / 含非数字字符 / 溢出)
 * @note  不用 strtoul(溢出会走 __rt_raise → _sys_exit 挂死 shell);
 *        非数字一律判失败, **不要静默当成 0** —— 那会让
 *        `xxx read abc` 悄悄作用于第 0 项, 表现为"不报错但结果不对"。
 * @code
 *   uint32_t idx;
 *   if (!hal_sh_parse_u32(argv[2], &idx)) {
 *       hal_sh_print("needs a number, got '%s'\r\n", argv[2]);
 *       return HAL_SH_ERR_PARAM;
 *   }
 * @endcode
 */
bool hal_sh_parse_u32(const char *s, uint32_t *val);

/* ── 底层 I/O（core / history 内部使用, 命令一般无需调用） ──────── */

/**
 * @brief 从绑定 UART 非阻塞读一个字节
 * @return 读到字节(0~255)；无数据返回 -1
 */
int hal_sh_getc(void);

/**
 * @brief 向绑定 UART 阻塞写一个字符
 * @param c 待发送字符
 */
void hal_sh_putc(char c);

/**
 * @brief 向绑定 UART 阻塞写一字符串（不含结尾 \0）
 * @param s 以 \0 结尾的字符串
 */
void hal_sh_puts(const char *s);

/* ── 历史接口（core 内部使用） ─────────────────────────────────── */

/**
 * @brief 追加一条命令到历史环形缓冲
 * @param cmd 命令字符串(以 \0 结尾)
 */
void hal_sh_history_add(const char *cmd);

/**
 * @brief 回退到更早一条历史（上方向键）
 * @return 历史字符串指针；无更早历史返回 NULL
 */
const char *hal_sh_history_prev(void);

/**
 * @brief 前进到更新一条历史（下方向键）
 * @return 历史字符串指针；已到最新(空行)返回 NULL
 */
const char *hal_sh_history_next(void);

/**
 * @brief 新行开始时将历史游标复位到"最新之后"
 */
void hal_sh_history_reset_cursor(void);

/**
 * @brief 打印全部已注册命令(名称 + 描述)
 * @details 遍历 `hal_sh_cmd` 段; 供内建 help 命令与 Tab 键复用。
 * @note  此函数在 core 实现(持有段边界), 供 ext 的 help 命令与 core 的 Tab 共用。
 */
void hal_sh_cmd_list_print(void);

/** @} */ /* end of defgroup hal_sh */

#ifdef __cplusplus
}
#endif

#endif /* HAL_SH_H */
