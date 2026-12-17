#include <stddef.h>
#include <stdint.h>
#include "task.h"

static struct Task* head = NULL;
static uint32_t next_task_id = 1;
static uint32_t registered_tasks = 0;

// -1: invalid task
// -2: already registered
int task_register(struct Task* new_task) {
    if (new_task == NULL) {
        return -1;
    }

    struct Task* temp = head;

    if (head == NULL) {
        new_task->next_task = NULL;
        head = new_task;
    } else {
        while (temp->next_task != NULL) {
            if (temp == new_task) {
                return -2;
            }
            temp = temp->next_task;
        }
        if (temp == new_task) {
            return -2;
        }
        new_task->next_task = NULL;
        temp->next_task = new_task;
    }
    new_task->id = next_task_id;
    next_task_id++;
    registered_tasks++;

    return 0;
}

struct Task* task_find(uint32_t id) {
    struct Task* temp = head;

    while (temp != NULL) {
        if (temp->id == id) {
            break;
        }
        temp = temp->next_task;
    }

    return temp;
}

uint32_t task_count(void) {
    return registered_tasks;
}