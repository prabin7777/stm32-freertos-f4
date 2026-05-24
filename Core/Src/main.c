#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

/* ---- Task handles (extern-declared in main.h for GDB inspection) ------- */
TaskHandle_t xBlinkyTaskHandle = NULL;
TaskHandle_t xUartTaskHandle   = NULL;

static QueueHandle_t xCountQueue;

/* ---- Forward declarations --------------------------------------------- */
static void vBlinkyTask(void *pvParameters);
static void vUartTask(void *pvParameters);

/* ======================================================================== */
int main(void)
{
    SystemClock_Config();   /* 84 MHz from HSI PLL                          */
    GPIO_Init();            /* PA5 = LD2 output                             */
    UART2_Init();           /* PA2/PA3, 115200, AF7                         */

    UART2_Print("\r\n=== FreeRTOS STM32F401 Nucleo ===\r\n");
    UART2_Print("Blinky + UART tasks starting...\r\n\r\n");

    xCountQueue = xQueueCreate(8, sizeof(uint32_t));
    configASSERT(xCountQueue != NULL);

    xTaskCreate(vBlinkyTask, "Blinky",
                configMINIMAL_STACK_SIZE * 2, NULL, 2, &xBlinkyTaskHandle);

    xTaskCreate(vUartTask, "UART",
                configMINIMAL_STACK_SIZE * 4, NULL, 1, &xUartTaskHandle);

    vTaskStartScheduler();

    /* Should never reach here — insufficient heap if we do */
    for (;;);
}

/* ---- Blinky task: toggles LD2 every 1 s, pushes count to queue --------- */
static void vBlinkyTask(void *pvParameters)
{
    (void)pvParameters;
    uint32_t count = 0;
    TickType_t xLastWake = xTaskGetTickCount();

    for (;;)
    {
        GPIOA->ODR ^= (1U << 5);   /* toggle PA5 (LD2) */
        count++;
        xQueueSend(xCountQueue, &count, 0);
        vTaskDelayUntil(&xLastWake, pdMS_TO_TICKS(1000));
    }
}

/* ---- UART task: receives count and prints it ---------------------------- */
static void vUartTask(void *pvParameters)
{
    (void)pvParameters;
    uint32_t count;
    char buf[64];

    for (;;)
    {
        if (xQueueReceive(xCountQueue, &count, portMAX_DELAY) == pdTRUE)
        {
            int len = snprintf(buf, sizeof(buf),
                               "[UART] Count: %lu  | Tick: %lu ms\r\n",
                               (unsigned long)count,
                               (unsigned long)xTaskGetTickCount());
            UART2_WriteBytes((uint8_t *)buf, (uint16_t)len);
        }
    }
}

/* ======================================================================== */
/* FreeRTOS hook implementations                                             */
/* ======================================================================== */

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    /* Print offending task name before halting */
    UART2_Print("\r\n[FATAL] Stack overflow in task: ");
    UART2_Print(pcTaskName);
    UART2_Print("\r\n");
    for (;;);
}

void vApplicationMallocFailedHook(void)
{
    UART2_Print("\r\n[FATAL] malloc failed — heap exhausted\r\n");
    for (;;);
}
