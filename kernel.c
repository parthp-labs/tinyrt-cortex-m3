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

    heap_free(allocated1);
    heap_free(allocated2);

    uint32_t* allocated4 = (uint32_t*)heap_allocate(6);
    *allocated4 = 6;
    // *(allocated3+1) = 18;
    // *(allocated3+2) = 19;
    // *(allocated3+3) = 20;

    uint32_t value = systick_count();
    return 0;
}