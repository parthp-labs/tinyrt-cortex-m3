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
    
    if (task_register(new_task) != 0) {
        kernel_free(new_task->stack_bottom);
        return NULL;
    }

    return new_task;
}