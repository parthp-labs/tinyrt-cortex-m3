#include <stdint.h>

#define STACK_START 0x20010000

void Reset_Handler(void);
void NMI_Handler()                      __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler()                __attribute__((weak, alias("Default_Handler")));
void MemoryManagementFault_Handler()    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler()                 __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler()               __attribute__((weak, alias("Default_Handler")));
void SVCall_Handler()                   __attribute__((weak, alias("Default_Handler")));
void DebugMonitor_Handler()             __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler()                   __attribute__((weak, alias("Default_Handler")));
void Systick_Handler()                  __attribute__((weak, alias("Default_Handler")));
// IRQ0 to 43

uint32_t vectors[] __attribute__((section(".isr_vector"), aligned(128))) = {
    STACK_START,
    (uint32_t)&Reset_Handler,
    (uint32_t)&NMI_Handler,
    (uint32_t)&HardFault_Handler,
    (uint32_t)&MemoryManagementFault_Handler,
    (uint32_t)&BusFault_Handler,
    (uint32_t)&UsageFault_Handler,
    0x00000000,
    0x00000000,
    0x00000000,
    0x00000000,
    (uint32_t)&SVCall_Handler,
    (uint32_t)&DebugMonitor_Handler,
    0x00000000,
    (uint32_t)&PendSV_Handler,
    (uint32_t)&Systick_Handler,
};

void Default_Handler(void) {
    while(1);
}

void Reset_Handler(void) {
    
}