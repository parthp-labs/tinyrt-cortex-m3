#include <stddef.h>
#include "systick.h"
#include "heap.h"
#include "task.h"


int kernel_init(void);
bool kernel_is_initialized(void);
void *kernel_malloc(size_t size);
int kernel_free(void *ptr);

void kernel_yield();
void kernel_sleep();
void kernel_delay(uint32_t duration);
void kernel_terminate();
void kernel_suspend();
void kernel_block();