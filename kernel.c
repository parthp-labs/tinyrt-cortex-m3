#include <stdint.h>
#include "systick.h"
#include "heap.h"

int main(void) {
    // Initialize System Tick
    systick_init();

    // Heap
    heap_init();
    uint32_t* allocated1 = (uint32_t*)heap_allocate(4);
    *allocated1 = 40;

    uint32_t* allocated2 = (uint32_t*)heap_allocate(4);
    *allocated2 = 41;

    uint32_t* allocated3 = (uint32_t*)heap_allocate(4);
    *allocated3 = 42;

    uint32_t* allocated4 = (uint32_t*)heap_allocate(6);
    *allocated4 = 43;

    heap_free(allocated2);
    heap_free(allocated3);

    uint32_t* allocated5 = (uint32_t*)heap_allocate(24);
    *allocated5 = 44;

    uint32_t value = systick_count();
    return 0;
}