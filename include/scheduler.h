#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

struct Task;

// Scheduler initialization
int scheduler_prepare_start(void);
struct Task* scheduler_get_initial_task(void);

// Scheduling
void scheduler_request_switch(void);
void scheduler_schedule(void);
struct Task* scheduler_get_current_task(void);

// Critical sections
void scheduler_lock(void);
void scheduler_unlock(void);

// Delayed task management
int scheduler_schedule_delay(struct Task* task, uint32_t duration);
int scheduler_wake_tasks(void);

#endif
