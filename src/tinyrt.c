#include "systick.h"
#include "heap.h"

int tinyrt_init(void) {
    int heap_result = heap_init();
    if (heap_result != 0) {
        return -1;
    }
    
    systick_init();
    return 0;
}