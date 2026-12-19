#include <stddef.h>
#include <stdbool.h>
#include "scheduler.h"
#include "task.h"

static struct Task *current_task = NULL;
static struct Task *initial_task = NULL;
static bool scheduler_prepared = false;

// -1: scheduler already initialized
// -2: no task is ready
int scheduler_prepare_start(void) {
    if (scheduler_prepared) {
        return -1;
    }

    initial_task = task_select_new_task();
    if (initial_task == NULL) {
        return -2;
    }

    scheduler_prepared = true;

    current_task = initial_task;
    current_task->state = TASK_RUNNING;
    __asm__ volatile("SVC #0");
    return 0;
}

__attribute__((naked)) void SVCall_Handler() {
    __asm__ volatile(
        "LDR R0, =initial_task  \n\t" // Load address of the 'initial_task' pointer
        "LDR R1, [R0]           \n\t" // Load the TCB struct pointer (initial_task) into R1
        "LDR R0, [R1, #20]      \n\t" // Load stack_ptr (present at offset 20 from the struct pointer)
        "LDMIA R0!, {R4-R11}    \n\t" // Restore R4-R11 registers from R0, advancing R0
        "MSR PSP, R0            \n\t" // Move the PSP register to the value R0 
        "LDR R0, =0xFFFFFFFD    \n\t"
        "MOV LR, R0             \n\t"
    );
    __asm__ volatile("BX LR\n\t");  // Return from exception
}

struct Task *scheduler_get_initial_task(void) {
    return initial_task;
}