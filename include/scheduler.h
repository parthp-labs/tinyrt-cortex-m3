#ifndef SCHEDULER_H
#define SCHEDULER_H

int scheduler_prepare_start(void);
struct Task *scheduler_get_initial_task(void);

#endif