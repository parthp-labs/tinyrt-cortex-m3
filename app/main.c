#include <stddef.h>
#include <stdint.h>

#include "task.h"
#include "tinyrt.h"

/* Debug variables for GDB */
volatile int stage = 0;
volatile int context_result = -99;

/* Dynamically created tasks */
struct Task *task_A = NULL;
struct Task *task_B = NULL;

static void sensor_task(void *arg)
{
    (void)arg;

    while (1) {
    }
}

static void communication_task(void *arg)
{
    (void)arg;

    while (1) {
    }
}

int main(void)
{   
    tinyrt_init();
    task_A = task_create(sensor_task, NULL, 512, 1);
    task_A->state = TASK_BLOCKED;
    task_B = task_create(communication_task, NULL, 512, 2);

    struct Task* selected = task_select_new_task();

    return 0;
}