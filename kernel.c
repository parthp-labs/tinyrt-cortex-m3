#include <stdint.h>
#include "systick.h"

int main(void) {
    // Initialize System Tick
    systick_init();
    
    uint32_t value = systick_count();
    return 0;
}