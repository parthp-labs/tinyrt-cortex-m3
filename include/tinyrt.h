#ifndef TINYRT_H
#define TINYRT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct Task tinyrt_task_t;
typedef void (*tinyrt_task_fn_t)(void *);

// Kernel lifecycle
void tinyrt_init(void);
bool tinyrt_is_initialized(void);
void tinyrt_start(void);

// Task management
tinyrt_task_t *tinyrt_task_create(tinyrt_task_fn_t task_func, void *args, uint32_t stack_size, uint8_t priority);

// Task operations
void tinyrt_delay(uint32_t ticks);
void tinyrt_yield(void);

// Time
uint32_t tinyrt_get_tick_count(void);

// Memory
void *tinyrt_malloc(size_t size);
int tinyrt_free(void *ptr);

#endif