#include "systick.h"

volatile uint32_t system_ticks = 0;

// Override the Systick interrupt handler
void Systick_Handler() {
    system_ticks++;
}

void systick_init() {
    *SYST_CSR = 0; // Disable the timer
    *SYST_RVR = 5999; // Set the reload (Value = 6000, accepts fclk x T - 1)
    *SYST_CVR = 0; // Reset the countdown value 
    *SYST_CSR = 0x07; // Enable and configure the timer     
}

uint32_t systick_count() {
    return system_ticks;
}

uint32_t systick_elapsed(uint32_t since) {
    // uint32_t subtraction automatically wraps modulo \(2^{32}\)
    uint32_t current = system_ticks;
    return current - since;
}
