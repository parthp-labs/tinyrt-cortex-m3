#include <stddef.h>
#include "task.h"
#include "tinyrt.h"

volatile int test_stage = 0;

struct Task* task_A = NULL;
struct Task* task_B = NULL;

void sensor_task(void *arg)
{
    while (1) {}
}

void communication_task(void *arg)
{
    while (1) {}
}

int stage = 0;

int main(void)
{
    stage++;

    tinyrt_init();

    task_A = task_create(sensor_task, NULL, 512, 2);
    stage++;
    task_B = task_create(sensor_task, NULL, 512, 1);
    
    if (task_A == NULL || task_B == NULL) {
        stage = -1;
    }
    stage++;
}