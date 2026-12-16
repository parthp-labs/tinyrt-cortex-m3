#include <stddef.h>
#include "systick.h"
#include "heap.h"

extern uint32_t _heap_start;
extern uint32_t _heap_end;

static bool kernel_initialized = false;

// -1: Already initialized
// -2: Heap initialization failed
int kernel_init(void) 
{
    if (kernel_initialized) {
        return -1;
    }

    if (heap_init() != 0) {
        return -2;
    }
    
    systick_init();
    kernel_initialized = true;

    return 0;
}

bool kernel_is_initialized(void) 
{
    return kernel_initialized;
}

void *kernel_malloc(size_t size) 
{
    if (!kernel_initialized){
        return NULL;
    }

    if (size == 0 || size > 4000) {
        return NULL;
    }  

    return heap_allocate(size);
}


// 0: success
// -1: kernel not initialized
// -2: Unable to free null pointer
// -3: unable to free pointer out of heap range
int kernel_free(void *ptr) 
{
    if (!kernel_initialized) {
        return -1;
    } else if (ptr == NULL) {
        return -2;
    } else if ((uintptr_t)ptr < (uintptr_t)&_heap_start || (uintptr_t)ptr >= ((uintptr_t)&_heap_end)) {
        return -3;
    }
    return heap_free(ptr);
}