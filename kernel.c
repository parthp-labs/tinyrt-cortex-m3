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

    uint32_t* allocated5 = (uint32_t*)heap_allocate(4);
    *allocated5 = 112;
    uint32_t* allocated6 = (uint32_t*)heap_allocate(4);
    *allocated6 = 120;
    heap_free(allocated4);
    uint32_t* allocated7 = (uint32_t*)heap_allocate(4);
    *allocated7 = 111;

    heap_free(allocated7);
    heap_free(allocated5);

    uint32_t* allocated8 = (uint32_t*)heap_allocate(16);
    *allocated8 = 101;

    uint32_t value = systick_count();
    return 0;
}