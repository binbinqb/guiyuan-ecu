/* Standalone boot must enter main without a debugger handling semihosting calls. */
__asm(".global __use_no_semihosting\n");
__asm(".global __ARM_use_no_argv\n");

void _sys_exit(int status)
{
    (void)status;
    for (;;) {
    }
}
