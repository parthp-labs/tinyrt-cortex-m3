#include <stdint.h>
#include "systick.h"
#include "heap.h"

volatile uint32_t debug_ticks = 0;

int main(void) {
    // Initialize System Tick
    systick_init();

    // Initialize Heap
    heap_init();
    
    debug_ticks = systick_count();

    return 0;
}