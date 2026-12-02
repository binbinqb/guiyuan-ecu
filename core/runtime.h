#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdint.h>

typedef void (*runtime_step_fn)(uint32_t now_ms);

/* Calls step in the selected runtime. Returns if the runtime cannot start. */
void runtime_run(runtime_step_fn step);

#endif
