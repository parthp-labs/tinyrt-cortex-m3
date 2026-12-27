#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "scheduler.h"
#include "systick.h"
#include "task.h"
#include "kernel.h"

#define PENDSV_BASEPRI_MASK 0xFFU
#define SCB_ICSR (*(volatile uint32_t *)0xE000ED04U)

struct DelayedTask {
    struct Task* task;
    uint32_t duration;
    uint32_t blocked_timestamp;
    struct DelayedTask* next_task;
};

#define DELAYED_TASK_SIZE sizeof(struct DelayedTask)

static volatile bool scheduler_prepared = false;

static struct Task *current_task = NULL;
static struct Task *initial_task = NULL;

static volatile uint32_t scheduler_lock_depth = 0;
static uint32_t previous_basepri = 0;

static struct DelayedTask* delayed_tasks_head = NULL;

static volatile bool reschedule_pending = false;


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

void scheduler_schedule(void) {
    struct Task* new_task = task_select_new_task();

    if (new_task == NULL) {
        new_task = idle_task;
    }

    current_task = new_task;
    current_task->state = TASK_RUNNING;
    systick_start_task_tick();
}

struct Task *scheduler_get_initial_task(void) {
    return initial_task;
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

__attribute__((naked)) void PendSV_Handler() {
    // Save the current task's context
    __asm__ volatile(
        "MRS   R0, PSP              \n\t"  // Read outgoing task's PSP
        "STMDB R0!, {R4-R11}        \n\t"  // Save R4-R11 onto its stack
        "LDR   R1, =current_task    \n\t"  // Address of current_task
        "LDR   R1, [R1]             \n\t"  // Get current TCB pointer
        "STR   R0, [R1, #20]        \n\t"  // Save updated SP in TCB
        "MOV R4, LR                 \n\t"  // Preserve the EXC_Return because BL will overwrites LR
    );
    // Wake delayed tasks
    __asm__ volatile("BL scheduler_wake_tasks");

    __asm__ volatile(
        "BL scheduler_schedule      \n\t"  // Hand control to scheduler_schedule function
    );
    // After return from the scheduler
    __asm__ volatile("MOV LR, R4         \n\t");  // Restore EXE_RETURN
    __asm__ volatile("LDR R0, =current_task  \n\t"
        "LDR R1, [R0]           \n\t" // Load the TCB struct pointer (current_task) into R1
        "LDR R0, [R1, #20]      \n\t" // Load stack_ptr (present at offset 20 from the struct pointer)
        "LDMIA R0!, {R4-R11}    \n\t" // Restore R4-R11 registers from R0, advancing R0
        "MSR PSP, R0            \n\t" // Move the PSP register to the value R0 
    );
    __asm__ volatile("BX LR \n\t");
}

void scheduler_request_switch() {
    SCB_ICSR = SCB_ICSR | 1 << 28;
}

struct Task* scheduler_get_current_task(void) {
    return current_task;
}

void scheduler_lock(void) {
    if (scheduler_lock_depth == 0) {
        uint32_t primask;
        uint32_t basepri;

        // Temporarily prevent interrupts while acquiring the lock.
        __asm volatile(
            "MRS %0, PRIMASK    \n\t"
            "CPSID i            \n\t"
            "MRS %1, BASEPRI    \n\t"
            : "=&r"(primask), "=&r"(basepri)
            :
            : "memory"
        );

        // Preserve the previous BASEPRI value.
        previous_basepri = basepri;
        
        // Mask PendSV without weakening an existing mask.
        uint32_t mask = PENDSV_BASEPRI_MASK;
        __asm volatile(
            "MSR BASEPRI_MAX, %0 \n\t"
            "DSB                \n\t"
            "ISB                \n\t"
            :
            : "r"(mask)
            : "memory"
        );

        scheduler_lock_depth = 1U;

        // Restore the previous PRIMASK state.
        __asm volatile(
            "MSR PRIMASK, %0"
            :
            : "r"(primask)
            : "memory"
        );
    }
    else {
        scheduler_lock_depth++;
    }
}

void scheduler_unlock(void) {
    if (scheduler_lock_depth == 0) {
        return;
    }

    scheduler_lock_depth--;

    // Restore the interrupt mask only at the outermost unlock.
    if (scheduler_lock_depth == 0) {
        uint32_t restore = previous_basepri;
        __asm volatile(
            "DMB                \n\t"
            "MSR BASEPRI, %0    \n\t"
            "DSB                \n\t"
            "ISB                \n\t"
            :
            : "r"(restore)
            : "memory"
        );
    }
}

// 0: Task Delayed
// -1: NULL task provided
// -2: Task is not blocked
// -3: Allocation failure
int scheduler_schedule_delay(struct Task* task, uint32_t duration) {
    if (task == NULL) {
        return -1;
    } else if (task->state != TASK_BLOCKED) {
        return -2;
    }

    scheduler_lock();

    struct DelayedTask* delayed_task = (struct DelayedTask*)kernel_malloc(sizeof(struct DelayedTask));

    // Allocation failure
    if (delayed_task == NULL) {
        scheduler_unlock();
        return -3;
    }

    delayed_task->task = task;
    delayed_task->next_task = NULL;
    delayed_task->duration = duration;
    delayed_task->blocked_timestamp = systick_count();

    if (delayed_tasks_head == NULL) {
        delayed_tasks_head = delayed_task;
    } else {
        struct DelayedTask* temp = delayed_tasks_head;

        while (temp->next_task != NULL) {
            temp = temp->next_task;
        }
        temp->next_task = delayed_task;
    }

    scheduler_unlock();
    return 0;
}


int scheduler_wake_tasks(void) {
    struct DelayedTask* temp = delayed_tasks_head;
    struct DelayedTask* prev = NULL;

    while (temp != NULL) {
        struct DelayedTask* next = temp->next_task;

        if (systick_elapsed(temp->blocked_timestamp) >= temp->duration) {
            temp->task->state = TASK_READY;

            if (temp == delayed_tasks_head) {
                delayed_tasks_head = next;
            } else {
                prev->next_task = next;
            }

            kernel_free(temp);
            temp = next;
            continue;
        }

        prev = temp;
        temp = next;
    }

    return 0;
}