#include <stddef.h>
#include <stdint.h>
#include "task.h"
#include "kernel.h"

#define TASK_METADATA_SIZE sizeof(struct Task)

static struct Task* head = NULL;
static uint32_t next_task_id = 1;
static uint32_t registered_tasks = 0;

// -1: invalid task
// -2: already registered
int task_register(struct Task* new_task) {
    if (new_task == NULL) {
        return -1;
    }

    struct Task* temp = head;

    if (head == NULL) {
        new_task->next_task = NULL;
        head = new_task;
    } else {
        while (temp->next_task != NULL) {
            if (temp == new_task) {
                heap_free(temp);
                return -2;
            }
            temp = temp->next_task;
        }
        if (temp == new_task) {
            heap_free(temp);
            return -2;
        }
        new_task->next_task = NULL;
        temp->next_task = new_task;
    }
    new_task->id = next_task_id;
    next_task_id++;
    registered_tasks++;

    return 0;
}

struct Task* task_find(uint32_t id) {
    struct Task* temp = head;

    while (temp != NULL) {
        if (temp->id == id) {
            break;
        }
        temp = temp->next_task;
    }

    return temp;
}

uint32_t task_count(void) {
    return registered_tasks;
}

// stack_bottom: lower address
// stack_top: higher address
struct Task* task_create(void (*task_func)(void*), void* args, uint32_t stack_size, uint8_t priority) {
    if (task_func == NULL || stack_size == 0) {
        return NULL;
    } 
    // Overflow protection
    else if (stack_size > UINT32_MAX - 7u) {
        return NULL;
    }
    uint32_t aligned_stack_size = (stack_size + 7u) & ~7u;

    // Overflow protection
    if ((size_t)aligned_stack_size > SIZE_MAX - TASK_METADATA_SIZE) {
        return NULL;
    }
    size_t total_size = (size_t)aligned_stack_size + TASK_METADATA_SIZE;
    uint8_t *allocation_base = kernel_malloc(total_size);

    if (allocation_base == NULL) {
        return NULL;
    }

    uint8_t *stack_top = allocation_base + aligned_stack_size;
    struct Task *new_task = (struct Task *)stack_top;
    new_task->stack_bottom = allocation_base;
    new_task->stack_top = stack_top;
    
    new_task->stack_size = aligned_stack_size;
    new_task->stack_ptr = NULL;
    new_task->next_task = NULL;
    new_task->task_func = task_func;
    new_task->priority = priority;
    new_task->arg = args;
    new_task->state = TASK_CREATED;
    
    if (task_prepare_initial_stack(new_task) != 0) {
        kernel_free(new_task->stack_bottom);
        return NULL;
    }

    if (task_register(new_task) != 0) {
        kernel_free(new_task->stack_bottom);
        return NULL;
    }

    new_task->state = TASK_READY;

    return new_task;
}

// -1: invalid task
// -2: invalid task state
// -3: insufficient stack size
// -4: invalid stack top or bottom
// -5: stack boundaries are inconsistent
// -6: invalid task function
// -7: stack_top is not properly aligned
int task_prepare_initial_stack(struct Task* task) {
    uintptr_t bottom = (uintptr_t)task->stack_bottom;
    uintptr_t top = (uintptr_t)task->stack_top;

    if (task == NULL) {
        return -1;
    } else if (task->state != TASK_CREATED) {
        return -2;
    } else if (task->stack_size <= 80) {
        return -3;
    } else if (task->stack_top == 0 || task->stack_bottom == 0) {
        return -4;
    } else if (top <= bottom || top - bottom != task->stack_size) {
        return -5;
    } else if (task->task_func == NULL) {
        return -6;
    } else if (((uintptr_t)task->stack_top & 0x7u) != 0) {
        return -7;
    }

    uint32_t* context_start = (uint32_t*)((uint8_t*)task->stack_top - 64);
    uint32_t* temp = (uint32_t*)context_start;

    // R4-R11
    for (int i=0;i<8;i++) {
        *temp = 0;
        temp++;
    }

    // R0 - task argument
    *temp = (uint32_t)(uintptr_t)task->arg;
    temp++;

    // R1-R3
    *temp = 0;
    temp++;
    *temp = 0;
    temp++;
    *temp = 0;
    temp++;

    // R12
    *temp = 0;
    temp++;

    // LR - Task exit handler
    *temp = (uint32_t)(uintptr_t)task_exit_handler;
    temp++;

    // PC - Task entry function
    *temp = (uint32_t)(uintptr_t)task->task_func;
    temp++;

    // xPSR - 0x01000000
    *temp = 0x01000000;
    temp++;

    task->stack_ptr = context_start;

    return 0;
}

struct Task* task_select_new_task(void) {
    struct Task* selected_task = head;

    struct Task* temp = head;
    
    while (temp != NULL) {
        if (temp->state != TASK_READY) {
            temp = temp->next_task;
            selected_task = temp;
            continue;
        } 
        // Temp has the highest possible priority
        else if (temp->priority == 0) {
            selected_task = temp;
            break;
        }
        // Temp has higher priority than the current highest priority
        else if (temp->priority < selected_task->priority) {
            selected_task = temp;
        }

        temp = temp->next_task;
    }

    return selected_task;
}

void task_exit_handler(void) {
    while(1) {};
}