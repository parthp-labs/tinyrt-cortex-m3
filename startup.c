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

extern uint32_t _data_la;
extern uint32_t _data_start;
extern uint32_t _data_end;

extern uint32_t _bss_start;
extern uint32_t _bss_end;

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
    // Copying data from flash to SRAM
    uint32_t* src = &_data_la;
    uint32_t* dest = &_data_start;

    while (dest != &_data_end) {
        *dest = *src;
        src++;
        dest++;
    }

    // Initilizing zeros in bss segment
    uint32_t* temp = &_bss_start;

    while (temp != &_bss_end) {
        *temp = 0;
        temp++;
    }
}