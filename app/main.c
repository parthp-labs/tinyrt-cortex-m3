
#include <stdint.h>

#include "tinyrt.h"
#include "task.h"
#include "kernel.h"
#include "systick.h"
#include "scheduler.h"

#define TASK_STACK_SIZE 512U
#define COMMON_DELAY_OFFSET 5000U

// Common absolute wake-up deadline
volatile uint32_t common_wake_tick = 0;

// Requested durations
volatile uint32_t task_a_requested = 0;
volatile uint32_t task_b_requested = 0;
volatile uint32_t task_c_requested = 0;

// Actual elapsed durations
volatile uint32_t task_a_elapsed = 0;
volatile uint32_t task_b_elapsed = 0;
volatile uint32_t task_c_elapsed = 0;

// Completion flags
volatile uint32_t task_a_finished = 0;
volatile uint32_t task_b_finished = 0;
volatile uint32_t task_c_finished = 0;

// Task handles
struct Task *task_a_handle;
struct Task *task_b_handle;
struct Task *task_c_handle;


// Higher-priority task
static void task_a(void *arg)
{
    (void)arg;

    uint32_t start = systick_count();
    uint32_t duration = common_wake_tick - start;

    task_a_requested = duration;

    kernel_delay(duration);

    task_a_elapsed = systick_elapsed(start);
    task_a_finished = 1;

    kernel_terminate();

    while (1);
}


// Medium-priority task
static void task_b(void *arg)
{
    (void)arg;

    uint32_t start = systick_count();
    uint32_t duration = common_wake_tick - start;

    task_b_requested = duration;

    kernel_delay(duration);

    task_b_elapsed = systick_elapsed(start);
    task_b_finished = 1;

    kernel_terminate();

    while (1);
}


// Lower-priority task
static void task_c(void *arg)
{
    (void)arg;

    uint32_t start = systick_count();
    uint32_t duration = common_wake_tick - start;

    task_c_requested = duration;

    kernel_delay(duration);

    task_c_elapsed = systick_elapsed(start);
    task_c_finished = 1;

    kernel_terminate();

    while (1);
}


int main(void)
{
    tinyrt_init();

    task_a_handle = task_create(
        task_a, NULL, TASK_STACK_SIZE, 1
    );

    task_b_handle = task_create(
        task_b, NULL, TASK_STACK_SIZE, 2
    );

    task_c_handle = task_create(
        task_c, NULL, TASK_STACK_SIZE, 3
    );

    if (task_a_handle == NULL ||
        task_b_handle == NULL ||
        task_c_handle == NULL)
    {
        while (1);
    }

    // Give all three tasks a common future deadline.
    common_wake_tick = systick_count() + COMMON_DELAY_OFFSET;

    scheduler_prepare_start();

    while (1)
    {
        __asm volatile("NOP");
    }
}
