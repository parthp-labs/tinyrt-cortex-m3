#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdbool.h>

int scheduler_prepare_start(void);
struct Task *scheduler_get_initial_task(void);
void scheduler_request_switch();
int scheduler_schedule(void);
struct Task* scheduler_get_current_task(void);
void scheduler_lock();
void scheduler_unlock();
bool scheduler_locked_state();

#endif