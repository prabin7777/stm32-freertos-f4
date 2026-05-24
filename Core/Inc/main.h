#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* Peripheral init */
void SystemClock_Config(void);
void GPIO_Init(void);
void UART2_Init(void);

/* UART helpers */
void UART2_WriteBytes(const uint8_t *data, uint16_t len);
void UART2_Print(const char *str);

/* Task handles — visible to GDB RTOS inspector */
extern TaskHandle_t xBlinkyTaskHandle;
extern TaskHandle_t xUartTaskHandle;

#endif /* MAIN_H */
