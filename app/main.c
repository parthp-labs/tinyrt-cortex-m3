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

/* Test stack and TCB for independent context preparation test */
_Alignas(8) static uint32_t test_stack[128];
static struct Task test_tcb;

/* Test task functions */
static void dummy_task(void *arg)
{
    (void)arg;

    while (1) {
    }
}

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

/* Test initial stack preparation independently */
static void test_initial_stack(void)
{
    test_tcb.stack_bottom = (uint8_t *)test_stack;
    test_tcb.stack_top = (uint8_t *)(test_stack + 128);
    test_tcb.stack_size = sizeof(test_stack);
    test_tcb.stack_ptr = NULL;

    test_tcb.task_func = dummy_task;
    test_tcb.arg = (void *)(uintptr_t)0x12345678;
    test_tcb.state = TASK_CREATED;

    context_result = task_prepare_initial_stack(&test_tcb);
}

int main(void)
{
    /* Stage 1: Initialize TinyRT */
    stage = 1;
    tinyrt_init();

    /* Stage 2: Test initial stack preparation */
    stage = 2;
    test_initial_stack();

    if (context_result != 0) {
        stage = -1;
        while (1) {
        }
    }

    /* Stage 3: Create first task */
    stage = 3;
    task_A = task_create(sensor_task, NULL, 512, 2);

    if (task_A == NULL) {
        stage = -2;
        while (1) {
        }
    }

    /* Stage 4: Create second task */
    stage = 4;
    task_B = task_create(communication_task, NULL, 512, 1);

    if (task_B == NULL) {
        stage = -3;
        while (1) {
        }
    }

    /* Stage 5: Tests completed; scheduler not started */
    stage = 5;

    while (1) {
    }

    return 0;
}