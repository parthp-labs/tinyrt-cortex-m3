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
    return 0;
}

struct Task *scheduler_get_initial_task(void) {
    return initial_task;
}