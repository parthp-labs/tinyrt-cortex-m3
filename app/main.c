#include <stddef.h>
#include "task.h"

volatile int test_stage = 0;

struct Task task_A = {0};
struct Task task_B = {0};
struct Task task_C = {0};
struct Task task_D = {0};

int result_A, result_B, result_C, result_D;
int duplicate_A, duplicate_C, null_result;

int main(void)
{
    // Initialize task states
    task_A.state = TASK_READY;
    task_B.state = TASK_READY;
    task_C.state = TASK_READY;
    task_D.state = TASK_READY;

    // Test 1: Register Task A
    result_A = task_register(&task_A);

    if (result_A != 0 || task_A.id != 1 ||
        task_A.next_task != NULL) {
        test_stage = -1;
        while (1);
    }
    test_stage = 1;

    // Test 2: Register Task B
    result_B = task_register(&task_B);

    if (result_B != 0 || task_B.id != 2 ||
        task_A.next_task != &task_B ||
        task_B.next_task != NULL) {
        test_stage = -2;
        while (1);
    }
    test_stage = 2;

    // Test 3: Register Task C
    result_C = task_register(&task_C);

    if (result_C != 0 || task_C.id != 3 ||
        task_B.next_task != &task_C ||
        task_C.next_task != NULL) {
        test_stage = -3;
        while (1);
    }
    test_stage = 3;

    // Test 4: Attempt duplicate registration of A
    duplicate_A = task_register(&task_A);

    if (duplicate_A != -2) {
        test_stage = -4;
        while (1);
    }

    // Verify that the list was not corrupted
    if (task_A.next_task != &task_B ||
        task_B.next_task != &task_C ||
        task_C.next_task != NULL) {
        test_stage = -5;
        while (1);
    }
    test_stage = 4;

    // Test 5: Attempt duplicate registration of C (last node)
    duplicate_C = task_register(&task_C);

    if (duplicate_C != -2) {
        test_stage = -6;
        while (1);
    }
    test_stage = 5;

    // Test 6: Register NULL
    null_result = task_register(NULL);

    if (null_result != -1) {
        test_stage = -7;
        while (1);
    }
    test_stage = 6;

    // Test 7: Register D with a pre-existing next pointer
    task_D.next_task = &task_A;

    result_D = task_register(&task_D);

    if (result_D != 0 || task_D.id != 4 ||
        task_D.next_task != NULL) {
        test_stage = -8;
        while (1);
    }
    test_stage = 7;

    // Test 8: Verify complete linked list
    if (task_A.next_task != &task_B ||
        task_B.next_task != &task_C ||
        task_C.next_task != &task_D ||
        task_D.next_task != NULL) {
        test_stage = -9;
        while (1);
    }
    test_stage = 8;

    while (1);
}