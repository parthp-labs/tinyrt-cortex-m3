#include <stdint.h>
#include "systick.h"
#include "heap.h"

int main(void) {
    // Initialize System Tick
    systick_init();

    // Heap
    heap_init();
    uint32_t* allocated1 = (uint32_t*)heap_allocate(4);
    *allocated1 = 15;

    uint32_t* allocated2 = (uint32_t*)heap_allocate(4);
    *allocated2 = 16;

    uint32_t* allocated3 = (uint32_t*)heap_allocate(4);
    *allocated3 = 17;

    uint32_t value = systick_count();
    return 0;
}