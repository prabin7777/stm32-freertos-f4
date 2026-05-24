#ifndef STM32F4XX_IT_H
#define STM32F4XX_IT_H

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void DebugMon_Handler(void);

/* SVC_Handler, PendSV_Handler, SysTick_Handler are provided by FreeRTOS port */

#endif /* STM32F4XX_IT_H */
