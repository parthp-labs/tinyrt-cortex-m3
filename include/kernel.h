#ifndef KERNEL_H
#define KERNEL_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

// Kernel lifecycle
int kernel_init(void);
bool kernel_is_initialized(void);

// Memory management
void *kernel_malloc(size_t size);
int kernel_free(void *ptr);

// Task runtime services
void kernel_yield(void);
void kernel_delay(uint32_t duration);
void kernel_terminate(void);

#endif