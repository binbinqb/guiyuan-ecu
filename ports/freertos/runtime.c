#include "runtime.h"
#include "hal_systick.h"
#include "FreeRTOS.h"
#include "task.h"

#define RUNTIME_STACK_WORDS 256U

static runtime_step_fn run_step;
static StaticTask_t runtime_task;
static StackType_t runtime_stack[RUNTIME_STACK_WORDS];

void vApplicationGetIdleTaskMemory(StaticTask_t **task, StackType_t **stack,
                                   uint32_t *stack_words)
{
    static StaticTask_t idle_task;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

    *task = &idle_task;
    *stack = idle_stack;
    *stack_words = configMINIMAL_STACK_SIZE;
}

static void runtime_main(void *arg)
{
    (void)arg;
    for (;;) {
        run_step(hal_systick_ms());
        vTaskDelay(1U);
    }
}

void runtime_run(runtime_step_fn step)
{
    run_step = step;
    if (xTaskCreateStatic(runtime_main, "runtime", RUNTIME_STACK_WORDS,
                          NULL, tskIDLE_PRIORITY + 1U, runtime_stack,
                          &runtime_task) == NULL) {
        return;
    }

    vTaskStartScheduler();
}
