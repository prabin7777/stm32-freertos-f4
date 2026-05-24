#include "stm32f4xx_it.h"
#include "stm32f4xx.h"
#include "main.h"

/* SVC_Handler, PendSV_Handler, SysTick_Handler are supplied by FreeRTOS    */
/* port.c via the macro aliases defined in FreeRTOSConfig.h.                 */

void NMI_Handler(void)
{
    for (;;);
}

/* Extract stacked registers and stop so GDB can inspect state */
__attribute__((used))
static void prvGetRegistersFromStack(uint32_t *pulFaultStackAddress)
{
    volatile uint32_t r0  = pulFaultStackAddress[0];
    volatile uint32_t r1  = pulFaultStackAddress[1];
    volatile uint32_t r2  = pulFaultStackAddress[2];
    volatile uint32_t r3  = pulFaultStackAddress[3];
    volatile uint32_t r12 = pulFaultStackAddress[4];
    volatile uint32_t lr  = pulFaultStackAddress[5];  /* Link register */
    volatile uint32_t pc  = pulFaultStackAddress[6];  /* Program counter */
    volatile uint32_t psr = pulFaultStackAddress[7];  /* Program status register */

    (void)r0; (void)r1; (void)r2; (void)r3;
    (void)r12; (void)lr; (void)pc; (void)psr;

    UART2_Print("\r\n[FAULT] HardFault — inspect locals in GDB\r\n");
    for (;;);
}

__attribute__((naked))
void HardFault_Handler(void)
{
    __asm volatile
    (
        " tst lr, #4                                          \n"
        " ite eq                                              \n"
        " mrseq r0, msp                                       \n"
        " mrsne r0, psp                                       \n"
        " ldr r1, [r0, #24]                                   \n"
        " ldr r2, handler2_address_const                      \n"
        " bx r2                                               \n"
        " handler2_address_const: .word prvGetRegistersFromStack \n"
    );
}

void MemManage_Handler(void)
{
    UART2_Print("\r\n[FAULT] MemManage\r\n");
    for (;;);
}

void BusFault_Handler(void)
{
    UART2_Print("\r\n[FAULT] BusFault\r\n");
    for (;;);
}

void UsageFault_Handler(void)
{
    UART2_Print("\r\n[FAULT] UsageFault\r\n");
    for (;;);
}

void DebugMon_Handler(void)
{
}
