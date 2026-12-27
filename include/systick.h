#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

// Interrupt handler
void Systick_Handler(void);

// Initialization
void systick_init(void);

// Time utilities
uint32_t systick_count(void);
uint32_t systick_elapsed(uint32_t since);

// Scheduler time-slice management
void systick_start_task_tick(void);

#endif
