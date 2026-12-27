#ifndef HEAP_H
#define HEAP_H

#include <stdint.h>

// Heap initialization
int heap_init(void);

// Memory allocation
void* heap_allocate(int32_t payload_size);
int heap_free(void* payload);

#endif
