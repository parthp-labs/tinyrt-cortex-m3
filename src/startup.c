#include <stdint.h>

extern uint32_t _stack_top;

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
void GPIOA_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void GPIOB_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void GPIOC_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void GPIOD_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void GPIOE_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void UART0_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void UART1_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void SSI0_IRQHandler()                  __attribute__((weak, alias("Default_Handler")));
void I2C0_IRQHandler()                  __attribute__((weak, alias("Default_Handler")));
void PWM0_FAULT_IRQHandler()            __attribute__((weak, alias("Default_Handler")));
void PWM0_0_FAULT_IRQHandler()          __attribute__((weak, alias("Default_Handler")));
void PWM0_1_FAULT_IRQHandler()          __attribute__((weak, alias("Default_Handler")));
void PWM0_2_FAULT_IRQHandler()          __attribute__((weak, alias("Default_Handler")));
void QEI0_FAULT_IRQHandler()            __attribute__((weak, alias("Default_Handler")));
void ADC0SS0_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void ADC0SS1_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void ADC0SS2_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void ADC0SS3_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void WATCHDOG0_IRQHandler()             __attribute__((weak, alias("Default_Handler")));
void TIMER0A_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER0B_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER1A_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER1B_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER2A_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER2B_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void COMP0_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void COMP1_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void COMP2_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void SYSCTL_IRQHandler()                __attribute__((weak, alias("Default_Handler")));
void FLASHCTL_IRQHandler()              __attribute__((weak, alias("Default_Handler")));
void GPIOF_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void GPIOG_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void UART2_IRQHandler()                 __attribute__((weak, alias("Default_Handler")));
void TIMER3A_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void TIMER3B_IRQHandler()               __attribute__((weak, alias("Default_Handler")));
void I2C1_IRQHandler()                  __attribute__((weak, alias("Default_Handler")));
void QEI1_IRQHandler()                  __attribute__((weak, alias("Default_Handler")));
void ETH_IRQHandler()                   __attribute__((weak, alias("Default_Handler")));
void HIB_IRQHandler()                   __attribute__((weak, alias("Default_Handler")));

extern uint32_t _data_la;
extern uint32_t _data_start;
extern uint32_t _data_end;

extern uint32_t _bss_start;
extern uint32_t _bss_end;

extern int main(void);

uint32_t vectors[] __attribute__((section(".isr_vector"), aligned(128))) = {
    (uint32_t)&_stack_top,
    (uint32_t)&Reset_Handler,
    (uint32_t)&NMI_Handler,
    (uint32_t)&HardFault_Handler,
    (uint32_t)&MemoryManagementFault_Handler,
    (uint32_t)&BusFault_Handler,
    (uint32_t)&UsageFault_Handler,
    0,
    0,
    0,
    0,
    (uint32_t)&SVCall_Handler,
    (uint32_t)&DebugMonitor_Handler,
    0,
    (uint32_t)&PendSV_Handler,
    (uint32_t)&Systick_Handler,

    // IRQs 0-43
    (uint32_t)&GPIOA_IRQHandler,
    (uint32_t)&GPIOB_IRQHandler,
    (uint32_t)&GPIOC_IRQHandler,
    (uint32_t)&GPIOD_IRQHandler,
    (uint32_t)&GPIOE_IRQHandler,
    (uint32_t)&UART0_IRQHandler,
    (uint32_t)&UART1_IRQHandler,
    (uint32_t)&SSI0_IRQHandler,
    (uint32_t)&I2C0_IRQHandler,
    (uint32_t)&PWM0_FAULT_IRQHandler,
    (uint32_t)&PWM0_0_FAULT_IRQHandler,
    (uint32_t)&PWM0_1_FAULT_IRQHandler,
    (uint32_t)&PWM0_2_FAULT_IRQHandler,
    (uint32_t)&QEI0_FAULT_IRQHandler,
    (uint32_t)&ADC0SS0_IRQHandler,
    (uint32_t)&ADC0SS1_IRQHandler,
    (uint32_t)&ADC0SS2_IRQHandler,
    (uint32_t)&ADC0SS3_IRQHandler,
    (uint32_t)&WATCHDOG0_IRQHandler,
    (uint32_t)&TIMER0A_IRQHandler,
    (uint32_t)&TIMER0B_IRQHandler,
    (uint32_t)&TIMER1A_IRQHandler,
    (uint32_t)&TIMER1B_IRQHandler,
    (uint32_t)&TIMER2A_IRQHandler,
    (uint32_t)&TIMER2B_IRQHandler,
    (uint32_t)&COMP0_IRQHandler,
    (uint32_t)&COMP1_IRQHandler,
    0,
    (uint32_t)&SYSCTL_IRQHandler,
    (uint32_t)&FLASHCTL_IRQHandler,
    (uint32_t)&GPIOF_IRQHandler,
    (uint32_t)&GPIOG_IRQHandler,
    0,
    (uint32_t)&UART2_IRQHandler,
    0,
    (uint32_t)&TIMER3A_IRQHandler,
    (uint32_t)&TIMER3B_IRQHandler,
    (uint32_t)&I2C1_IRQHandler,
    (uint32_t)&QEI1_IRQHandler,
    0,
    0,
    0,
    (uint32_t)&ETH_IRQHandler,
    (uint32_t)&HIB_IRQHandler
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

    // Transferring control to main
    main();

    while(1);
}