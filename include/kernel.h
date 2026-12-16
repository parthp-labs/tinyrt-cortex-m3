#include <stddef.h>
#include "systick.h"
#include "heap.h"

int kernel_init(void);
bool kernel_is_initialized(void);
void *kernel_malloc(size_t size);
int kernel_free(void *ptr);