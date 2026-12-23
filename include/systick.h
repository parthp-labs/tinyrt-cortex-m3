#include <stdint.h>

#define SYST_CSR ((volatile uint32_t *)0xE000E010)
#define SYST_RVR ((volatile uint32_t *)0xE000E014)
#define SYST_CVR ((volatile uint32_t *)0xE000E018)

extern volatile uint32_t system_ticks;

void Systick_Handler();
void systick_init();
uint32_t systick_count();
uint32_t systick_elapsed(uint32_t since);
void systick_start_task_tick();
