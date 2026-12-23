#include <stdbool.h>
#include "systick.h"
#include "scheduler.h"
#include "task.h"

#define SWITCH_QUANTUM 10 // ms
volatile uint32_t system_ticks = 0;
volatile uint32_t last_quantum_tick = 0;

void Systick_Handler() {
    system_ticks++;

    if (!scheduler_locked_state() && (systick_elapsed(last_quantum_tick)) >= SWITCH_QUANTUM) {
        struct Task* current_task = scheduler_get_current_task();

        if (current_task->state == TASK_RUNNING) {
            current_task->state = TASK_PREEMPTED;
        }
        scheduler_request_switch();
    }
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

void systick_start_task_tick() {
    last_quantum_tick = system_ticks;
}
