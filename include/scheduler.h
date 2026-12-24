#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdint.h>

struct DelayedTask {
    struct Task* task;
    uint32_t duration;
    uint32_t blocked_timestamp;
    struct DelayedTask* next_task;
};

int scheduler_prepare_start(void);
struct Task *scheduler_get_initial_task(void);
void scheduler_request_switch();
int scheduler_schedule(void);
struct Task* scheduler_get_current_task(void);
void scheduler_lock();
void scheduler_unlock();
int scheduler_schedule_delay(struct Task* task, uint32_t duration);
int scheduler_wake_tasks(void);

#endif