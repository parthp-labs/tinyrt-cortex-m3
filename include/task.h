#ifndef TASK_H
#define TASK_H

#include <stdint.h>

enum TaskState
{
    TASK_CREATED,
    TASK_READY,
    TASK_YIELD,
    TASK_PREEMPTED,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_SUSPENDED,
    TASK_TERMINATED,
};

struct Task
{
    uint32_t id;
    void (*task_func)(void *);
    uint8_t *stack_top; // Highest address; exclusive upper boundary
    uint32_t stack_size;
    uint8_t *stack_bottom; // Lowest address; lower boundary
    uint32_t *stack_ptr;
    enum TaskState state;
    void *arg;
    uint8_t priority; // Lower num means higher priority
    struct Task *next_task;
    uint8_t *allocation_base;
};

extern struct Task *idle_task;

int task_register(struct Task *new_task);
struct Task *task_find(uint32_t id);
struct Task *task_find_terminated(void);
int task_remove(uint32_t id);
uint32_t task_count(void);

struct Task *task_create(
    void (*task_func)(void *),
    void *args,
    uint32_t stack_size,
    uint8_t priority
);

int task_prepare_initial_stack(struct Task *task);
struct Task *task_select_new_task(void);
void task_exit_handler(void);
void task_idle(void *args);

#endif