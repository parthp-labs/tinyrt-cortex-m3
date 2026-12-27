#include <stddef.h>
#include <stdint.h>

#include "task.h"
#include "kernel.h"
#include "scheduler.h"

#define TASK_METADATA_SIZE sizeof(struct Task)
#define LOWEST_PRIORITY 50

static struct Task *head = NULL;
struct Task *idle_task = NULL;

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
                kernel_free(temp);
                return -2;
            }
            temp = temp->next_task;
        }
        if (temp == new_task) {
            kernel_free(temp);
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

struct Task* task_find_terminated() {
    struct Task* temp = head->next_task;

    while (temp != NULL) {
        if (temp->state == TASK_TERMINATED) {
            return temp;
        }
        temp = temp->next_task;
    }

    return temp;
}

// -1: task not found
// -2: unable to remove idle task
// -3: error while freeing task memory
int task_remove(uint32_t id) {
    scheduler_lock();
    struct Task* temp = head;
    
    if (temp == NULL || temp->next_task == NULL) {
        scheduler_unlock();
        return -1;
    }
    // Trying to remove idle task
    else if (temp->id == LOWEST_PRIORITY) {
        scheduler_unlock();
        return -2;
    }

    // First node is the required task
    struct Task* required_task = temp;
    if (temp->id == id) {
        head = temp->next_task;
        registered_tasks--;
     
    } else {
        // Traversing further to find the task
        while (temp->next_task != NULL && temp->next_task->id != id) {
            temp = temp->next_task;
        }

        // No task found, temp reached the end
        if (temp == NULL || temp->id == LOWEST_PRIORITY || temp->next_task == NULL) {
            scheduler_unlock();
            return -1;
        }

        // Required task is temp->next_task
        required_task = temp->next_task;
        temp->next_task = temp->next_task->next_task;
        registered_tasks--;
    }

    scheduler_unlock();
    if (kernel_free(required_task->stack_bottom) != 0) {
        return -3;
    }
}

uint32_t task_count(void) {
    return registered_tasks;
}

// stack_bottom: lower address
// stack_top: higher address
struct Task* task_create(void (*task_func)(void*), void* args, uint32_t stack_size, uint8_t priority) {
    scheduler_lock();
    if (task_func == NULL || stack_size == 0) {
        scheduler_unlock();
        return NULL;
    } 
    // Overflow protection
    else if (stack_size > UINT32_MAX - 7u) {
        scheduler_unlock();
        return NULL;
    }
    uint32_t aligned_stack_size = (stack_size + 7u) & ~7u;

    // Overflow protection
    if ((size_t)aligned_stack_size > SIZE_MAX - TASK_METADATA_SIZE) {
        scheduler_unlock();
        return NULL;
    }
    size_t total_size = (size_t)aligned_stack_size + TASK_METADATA_SIZE;
    uint8_t *allocation_base = kernel_malloc(total_size);

    if (allocation_base == NULL) {
        scheduler_unlock();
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
        scheduler_unlock();
        kernel_free(new_task->stack_bottom);
        return NULL;
    }

    if (task_register(new_task) != 0) {
        scheduler_unlock();
        kernel_free(new_task->stack_bottom);
        return NULL;
    }

    new_task->state = TASK_READY;
    scheduler_unlock();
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

static int task_is_eligible(struct Task *task, struct Task *current_task) {
    if (task == NULL) {
        return 0;
    }

    // A task that just yielded cannot be selected again in the same scheduling decision.
    if (task == current_task && task->state == TASK_YIELD) {
        return 0;
    }

    switch (task->state) {
        case TASK_READY:
        case TASK_PREEMPTED:
        case TASK_YIELD:
            return 1;
        // Retain the current task during a wake-up-only scheduling decision.
        case TASK_RUNNING:
            return task == current_task;
        default:
            return 0;
    }
}

struct Task* task_select_new_task(void) {
    // Head represents the idle task.
    if (head == NULL) {
        return NULL;
    }

    struct Task* first_task = head->next_task;
    struct Task* current = scheduler_get_current_task();

    if (first_task == NULL) {
        return NULL;
    }

    struct Task* temp = first_task;

    struct Task* selected_task = NULL;
    uint8_t best_priority = 0;
    int found = 0;

    // Find the highest-priority eligible task. (lowest priority number)
    while (temp != NULL) {
        if (task_is_eligible(temp, current)) {
            if (!found || temp->priority < best_priority) {
                best_priority = temp->priority;
                found = 1;
            }
        }
        temp = temp->next_task;
    }

    // No application task is eligible.
    if (!found) {
        return NULL;
    }

    // If the current task is still RUNNING and has the highest priority, retain it. This avoids switching unnecessarily during a delayed-task wake-up scan.
    if (current != NULL && current != head && current->state == TASK_RUNNING && current->priority == best_priority) {
        return current;
    }

    // Select the next eligible task with the
    // highest priority, using circular list traversal.
    // round-robin behaviour for equal
    // priority tasks.
    struct Task* start = first_task;

    if (current != NULL && current != head && current->next_task != NULL) {
        start = current->next_task;
    }

    // Search from the task following current to the end.
    temp = start;
    while (temp != NULL) {
        if (task_is_eligible(temp, current) && temp->priority == best_priority) {
            selected_task = temp;
            break;
        }

        temp = temp->next_task;
    }

    // Wrap around to the beginning of the application list.
    if (selected_task == NULL && start != first_task) {
        temp = first_task;

        while (temp != start) {
            if (task_is_eligible(temp, current) &&
                temp->priority == best_priority) {
                selected_task = temp;
                break;
            }
            temp = temp->next_task;
        }
    }

    return selected_task;
}
void task_exit_handler(void) {
    // Mark the current task terminated
    scheduler_get_current_task()->state = TASK_TERMINATED;

    // Request context switch to switch to other available task
    scheduler_request_switch();
}


void task_idle(void* args) {
    // Getting the terminated tasks
    struct Task* terminated_task = task_find_terminated();

    // Removing and freeing all the terminated tasks
    while(terminated_task != NULL) {
        int task_remove_result = task_remove(terminated_task->id);
        terminated_task = task_find_terminated();
    }

    while(1);
}