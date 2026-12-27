#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "kernel.h"
#include "systick.h"
#include "heap.h"
#include "task.h"
#include "scheduler.h"

// System Control Block register
#define SCB_SHPR3 (*(volatile uint32_t *)0xE000ED20U)

// Exception priority field positions
#define SYSTICK_PRIO_POS 24U
#define PENDSV_PRIO_POS  16U

// Exception priorities
#define SYSTICK_PRIORITY 0x80U
#define PENDSV_PRIORITY  0xFFU

// Linker-provided memory boundaries
extern uint32_t _heap_start;
extern uint32_t _heap_end;

// Internal kernel state
static bool kernel_initialized = false;

// -1: Already initialized
// -2: Heap initialization failed
int kernel_init(void) 
{
    if (kernel_initialized) {
        return -1;
    }

    if (heap_init() != 0) {
        return -2;
    }


    // Set PendSV to lowest priority
    SCB_SHPR3 =
    (SCB_SHPR3 & ~((0xFFU << SYSTICK_PRIO_POS) |
                   (0xFFU << PENDSV_PRIO_POS)))
    | (SYSTICK_PRIORITY << SYSTICK_PRIO_POS)
    | (PENDSV_PRIORITY << PENDSV_PRIO_POS);
    
    systick_init();
    kernel_initialized = true;

    // For current solution, I am blocking the scheduler until a valid task has been encountered
    scheduler_lock();
    idle_task = task_create(task_idle, NULL, 512, 50);
    if (idle_task == NULL) {
        return -3;
    }

    scheduler_unlock();
    return 0;
}

bool kernel_is_initialized(void) 
{
    return kernel_initialized;
}

void *kernel_malloc(size_t size) 
{
    if (!kernel_initialized){
        return NULL;
    }

    if (size == 0 || size > 4000) {
        return NULL;
    }  

    return heap_allocate(size);
}

// 0: success
// -1: kernel not initialized
// -2: Unable to free null pointer
// -3: unable to free pointer out of heap range
int kernel_free(void *ptr) 
{
    if (!kernel_initialized) {
        return -1;
    } else if (ptr == NULL) {
        return -2;
    } else if ((uintptr_t)ptr < (uintptr_t)&_heap_start || (uintptr_t)ptr >= ((uintptr_t)&_heap_end)) {
        return -3;
    }
    return heap_free(ptr);
}

void kernel_yield() {
    scheduler_get_current_task()->state = TASK_YIELD;
    scheduler_request_switch();
}

void kernel_sleep() {
    scheduler_get_current_task()->state = TASK_BLOCKED;
    scheduler_request_switch();
}

void kernel_delay(uint32_t duration) {
    if (duration <= 0) {
        return;
    }

    struct Task* current_task = scheduler_get_current_task();
    // Add the task to the delay task management link
    current_task->state = TASK_BLOCKED;
    if (scheduler_schedule_delay(current_task, duration) != 0){
        return;
    }
    
    scheduler_request_switch();
}

void kernel_terminate() {
    scheduler_get_current_task()->state = TASK_TERMINATED;
    scheduler_request_switch();
}

void kernel_suspend() {
    scheduler_get_current_task()->state = TASK_SUSPENDED;
    scheduler_request_switch();
}

void kernel_block() {
    scheduler_get_current_task()->state = TASK_BLOCKED;
    scheduler_request_switch();
}