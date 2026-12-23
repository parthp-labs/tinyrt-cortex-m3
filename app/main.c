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

volatile uint32_t sensor_counter = 0;
volatile uint32_t sensor_yield_count = 0;

volatile uint32_t communication_counter = 0;
volatile uint32_t monitoring_counter = 0;

static void sensor_task(void *arg)
{
    (void)arg;

    while (1) {

        for (volatile uint32_t i = 0; i < 50000; i++) {
            sensor_counter++;
        }

        sensor_yield_count++;

        kernel_yield();
    }
}

static void communication_task(void *arg)
{
    (void)arg;

    while (1) {
        communication_counter++;
    }
}

static void monitoring_task(void *arg)
{
    (void)arg;

    while (1) {
        monitoring_counter++;
    }
}


int main(void)
{   
    tinyrt_init();
    struct Task* sensor = task_create(sensor_task, NULL, 512, 0);
    struct Task* communication = task_create(communication_task, NULL, 512, 1);
    struct Task* monitoring = task_create(monitoring_task, NULL, 512, 1);


    int scheduler_result = scheduler_prepare_start();

    return 0;
}