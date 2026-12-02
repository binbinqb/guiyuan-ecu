/* 无调试器启动所需的 C 库桩。非 microlib 下，armlink 默认把 stdio 等
 * 语义链接到半主机调用，独立运行时会触发 BKPT 挂死，因此显式声明不使用
 * 半主机，并提供这些桩。运行期输出走 hal_sh，不经过 C 库 stdio。 */

__asm(".global __use_no_semihosting\n\t");
__asm(".global __ARM_use_no_argv\n\t");

void _sys_exit(int status)
{
    (void)status;
    for (;;) {
    }
}

int _sys_close(int fd)
{
    (void)fd;
    return -1;
}

int _sys_open(const char *name, int mode)
{
    (void)name;
    (void)mode;
    return -1;
}

int _sys_read(int fd, char *buf, int len)
{
    (void)fd;
    (void)buf;
    (void)len;
    return 0;
}

int _sys_write(int fd, const char *buf, int len)
{
    (void)fd;
    (void)buf;
    return len;
}

int _sys_istty(int fd)
{
    (void)fd;
    return 0;
}

int _sys_seek(int fd, long offset)
{
    (void)fd;
    (void)offset;
    return -1;
}

long _sys_flen(int fd)
{
    (void)fd;
    return 0L;
}

void _ttywrch(int ch)
{
    (void)ch;
}
