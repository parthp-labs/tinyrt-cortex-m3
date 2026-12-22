#include <stddef.h>
#include <stdint.h>

#include "task.h"
#include "tinyrt.h"
#include "scheduler.h"
#include "kernel.h"

/* Debug variables for GDB */
volatile int stage = 0;
volatile int context_result = -99;

/* Dynamically created tasks */
struct Task *task_A = NULL;
struct Task *task_B = NULL;

static void sensor_task(void *arg)
{
    (void)arg;
    int i=0;
    while (i!=3) {
        i++;
    }       
    kernel_yield();
    
    i = 0;
    while (i!=2) {
        i++;
    }
    kernel_terminate();
}

static void communication_task(void *arg)
{
    (void)arg;
    int i=0;
    while (i!=3) {
        i++;
    }   
    kernel_yield();

    i=0;
    while (i!=3) {
        i++;
    }
    kernel_suspend();
}

int main(void)
{   
    tinyrt_init();
    task_A = task_create(sensor_task, NULL, 512, 1);
    task_B = task_create(communication_task, NULL, 512, 2);

    int scheduler_result = scheduler_prepare_start();

    return 0;
}