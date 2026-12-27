#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "tinyrt.h"
#include "kernel.h"
#include "task.h"
#include "scheduler.h"
#include "systick.h"

// Kernel lifecycle
void tinyrt_init(void) {
    if (!kernel_is_initialized()) {
        kernel_init();
    }
}

bool tinyrt_is_initialized(void) {
    return kernel_is_initialized();
}

void tinyrt_start(void) {
    if (!kernel_is_initialized()) {
        return;
    }

    scheduler_prepare_start();
}


// Task management
tinyrt_task_t* tinyrt_task_create(tinyrt_task_fn_t task_func, void* args, uint32_t stack_size, uint8_t priority) {
    if (!kernel_is_initialized()) {
        return NULL;
    }

    return (tinyrt_task_t*)task_create(task_func, args, stack_size, priority);
}

// Task runtime operations
void tinyrt_delay(uint32_t ticks) {
    if (!kernel_is_initialized()) {
        return;
    }

    kernel_delay(ticks);
}

void tinyrt_yield(void) {
    if (!kernel_is_initialized()) {
        return;
    }

    kernel_yield();
}

// Time utilities
uint32_t tinyrt_get_tick_count(void) {
    if (!kernel_is_initialized()) {
        return 0;
    }

    return systick_count();
}

// Dynamic memory management
void* tinyrt_malloc(size_t size) {
    if (!kernel_is_initialized()) {
        return NULL;
    }

    return kernel_malloc(size);
}

int tinyrt_free(void* ptr) {
    if (!kernel_is_initialized()) {
        return -1;
    }

    return kernel_free(ptr);
}