#include "tinyrt.h"

int main() {
    if (tinyrt_init() != 0) {
        return -1;
    }
    
    return 0;
}